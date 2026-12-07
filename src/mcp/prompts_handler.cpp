#include "prompts_handler.h"

#include <algorithm>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "params.h"
#include "rpc_errors.h"
#include "wire_json.h"

namespace dsb::mcp {
namespace {

constexpr std::string_view kArgumentsPointer = "/params/arguments";

Json ArgumentJson(const PromptArgument& argument) {
  Json json = Json::object();
  json["name"] = argument.name;
  SetIfNotEmpty(json, "title", argument.title);
  SetIfNotEmpty(json, "description", argument.description);
  json["required"] = argument.required;
  return json;
}

Json PromptJson(const Prompt& prompt) {
  Json json = Json::object();
  json["name"] = prompt.name;
  SetIfNotEmpty(json, "title", prompt.title);
  SetIfNotEmpty(json, "description", prompt.description);
  if (!prompt.arguments.empty()) {
    Json arguments = Json::array();
    for (const PromptArgument& argument : prompt.arguments) {
      arguments.push_back(ArgumentJson(argument));
    }
    json["arguments"] = std::move(arguments);
  }
  return json;
}

Json ResultJson(const PromptResult& result) {
  Json json = Json::object();
  SetIfNotEmpty(json, "description", result.description);
  Json messages = Json::array();
  for (const PromptMessage& message : result.messages) {
    messages.push_back(
        {{"role", message.role == PromptMessage::Role::kAssistant ? "assistant" : "user"},
         {"content", ContentBlockJson(message.content)}});
  }
  json["messages"] = std::move(messages);
  return json;
}

std::vector<std::string_view> ArgumentNames(const Prompt& prompt) {
  std::vector<std::string_view> names;
  names.reserve(prompt.arguments.size());
  for (const PromptArgument& argument : prompt.arguments) {
    names.emplace_back(argument.name);
  }
  return names;
}

Expected<PromptArguments, RpcError> ReadArguments(const Json& object, const Prompt& prompt) {
  const std::vector<std::string_view> known = ArgumentNames(prompt);
  PromptArguments arguments;
  for (auto it = object.begin(); it != object.end(); ++it) {
    const std::string& key = it.key();
    const std::string pointer = JsonPointerAppend(kArgumentsPointer, key);
    if (std::ranges::find(known, key) == known.end()) {
      return Unexpected(UnknownName("argument", key, known, pointer));
    }
    if (!it.value().is_string()) {
      return Unexpected(InvalidParams(
          std::format("Expected a string for argument '{}', got {}", key, JsonTypeName(it.value())),
          pointer));
    }
    arguments.emplace(key, it.value().get<std::string>());
  }
  return arguments;
}

Expected<void, RpcError> CheckRequired(const PromptArguments& arguments, const Prompt& prompt) {
  for (const PromptArgument& argument : prompt.arguments) {
    if (argument.required && !arguments.contains(argument.name)) {
      return Unexpected(InvalidParams(
          std::format("Missing required argument '{}' of prompt '{}'", argument.name, prompt.name),
          JsonPointerAppend(kArgumentsPointer, argument.name)));
    }
  }
  return {};
}

}  // namespace

MethodResult ListPrompts(const RequestContext& context, const PromptRegistry& prompts) {
  if (Expected<void, RpcError> cursor = RejectCursor(context); !cursor) {
    return Unexpected(std::move(cursor).error());
  }
  Json list = Json::array();
  for (const Prompt& prompt : prompts.Prompts()) {
    list.push_back(PromptJson(prompt));
  }
  return Json{{"prompts", std::move(list)}};
}

MethodResult GetPrompt(const RequestContext& context, const PromptRegistry& prompts) {
  Expected<std::string, RpcError> name = RequiredString(context, "name");
  if (!name) {
    return Unexpected(std::move(name).error());
  }
  const Prompt* prompt = prompts.Find(*name);
  if (prompt == nullptr) {
    return Unexpected(UnknownName("prompt", *name, prompts.Names(), "/params/name"));
  }
  Expected<Json, RpcError> object = OptionalObject(context, "arguments");
  if (!object) {
    return Unexpected(std::move(object).error());
  }
  Expected<PromptArguments, RpcError> arguments = ReadArguments(*object, *prompt);
  if (!arguments) {
    return Unexpected(std::move(arguments).error());
  }
  if (Expected<void, RpcError> complete = CheckRequired(*arguments, *prompt); !complete) {
    return Unexpected(std::move(complete).error());
  }
  const Expected<PromptResult> result = prompt->handler(*arguments);
  if (!result) {
    return Unexpected(ToRpcError(result.error()));
  }
  return ResultJson(*result);
}

}  // namespace dsb::mcp
