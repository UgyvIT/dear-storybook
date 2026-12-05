#include "dsb/mcp/server.h"

#include <format>
#include <utility>

#include <nlohmann/json.hpp>

#include "dsb/base/log.h"
#include "dsb/base/strings.h"
#include "dsb/mcp/json_rpc.h"

#include "dispatcher.h"
#include "lifecycle.h"
#include "method_table.h"
#include "params.h"
#include "prompts_handler.h"
#include "resources_handler.h"
#include "skill_registry.h"
#include "tools_handler.h"

namespace dsb::mcp {
namespace {

constexpr std::string_view kLogCategory = "mcp";

std::string OversizedReply(std::size_t limit) {
  LogWarn(kLogCategory, "Discarded an incoming line over {} bytes", limit);
  return Serialize(ErrorResponse(
      std::nullopt,
      {.code = kInvalidRequest,
       .message = std::format("Message exceeds the limit of {} bytes and was discarded", limit)}));
}

}  // namespace

// Heap-allocated, so the method handlers can keep pointers to it while the Server moves.
struct Server::Impl {
  explicit Impl(ServerInfo server_info);

  // What the server offers, as initialize and server/discover advertise it: a capability
  // appears once something is registered for it.
  [[nodiscard]] Json Capabilities() const;

  [[nodiscard]] std::optional<std::string> Handle(Message message) const;

  void AddLifecycleMethods();
  void AddToolMethods();
  void AddResourceMethods();
  void AddSkillMethods();
  void AddPromptMethods();

  // A skill's file, or the provider's resource; kNotFound when neither has `uri`.
  [[nodiscard]] Expected<std::vector<ResourceContents>> Read(std::string_view uri) const;

  ServerInfo info;
  Json implementation;  // ImplementationJson(info), sent with every result
  ToolRegistry tools;
  std::unique_ptr<ResourceProvider> resources;  // null: no resources capability
  SkillRegistry skills;
  PromptRegistry prompts;
  MethodTable methods;
};

Server::Impl::Impl(ServerInfo server_info)
    : info(std::move(server_info)), implementation(ImplementationJson(info)) {
  AddLifecycleMethods();
  AddToolMethods();
  AddResourceMethods();
  AddSkillMethods();
  AddPromptMethods();
}

Json Server::Impl::Capabilities() const {
  Json capabilities = Json::object();
  if (!tools.Empty()) {
    capabilities["tools"] = {{"listChanged", false}};
  }
  if (resources != nullptr) {
    capabilities["resources"] = Json::object();
  }
  if (!prompts.Empty()) {
    capabilities["prompts"] = Json::object();
  }
  if (!skills.Empty()) {
    capabilities["extensions"] = {{kSkillsExtension, Json::object()}};
  }
  return capabilities;
}

void Server::Impl::AddLifecycleMethods() {
  methods.Add("initialize", {.handler = [this](const RequestContext& context) {
                return Initialize(context, info, Capabilities());
              }});
  methods.Add("ping",
              {.handler = [](const RequestContext&) -> MethodResult { return Json::object(); }});
  methods.Add("server/discover", {.kind = ResultKind::kCacheable,
                                  .handler = [this](const RequestContext&) -> MethodResult {
                                    return Discover(info, Capabilities());
                                  }});
}

void Server::Impl::AddToolMethods() {
  const auto offered = [this] { return !tools.Empty(); };
  methods.Add(
      "tools/list",
      {.kind = ResultKind::kCacheable,
       .handler = [this](const RequestContext& context) { return ListTools(context, tools); },
       .available = offered});
  methods.Add(
      "tools/call",
      {.handler = [this](const RequestContext& context) { return CallTool(context, tools); },
       .available = offered});
}

// The handlers run only while a provider is set: the availability check comes first.
void Server::Impl::AddResourceMethods() {
  const auto offered = [this] { return resources != nullptr; };
  methods.Add("resources/list", {.kind = ResultKind::kCacheable,
                                 .handler =
                                     [this](const RequestContext& context) {
                                       return ListResources(context, *resources);
                                     },
                                 .available = offered});
  methods.Add("resources/templates/list", {.kind = ResultKind::kCacheable,
                                           .handler =
                                               [this](const RequestContext& context) {
                                                 return ListResourceTemplates(context, *resources);
                                               },
                                           .available = offered});
  // Skill files are read here too, with or without a provider.
  methods.Add("resources/read",
              {.kind = ResultKind::kCacheable,
               .handler =
                   [this](const RequestContext& context) {
                     return ReadResource(context,
                                         [this](std::string_view uri) { return Read(uri); });
                   },
               .available = [this] { return resources != nullptr || !skills.Empty(); }});
}

void Server::Impl::AddSkillMethods() {
  methods.Add("skills/list", {.kind = ResultKind::kCacheable,
                              .handler = [this](const RequestContext& context) -> MethodResult {
                                if (Expected<void, RpcError> cursor = RejectCursor(context);
                                    !cursor) {
                                  return Unexpected(std::move(cursor).error());
                                }
                                return skills.List();
                              },
                              .available = [this] { return !skills.Empty(); }});
}

Expected<std::vector<ResourceContents>> Server::Impl::Read(std::string_view uri) const {
  if (std::optional<ResourceContents> file = skills.Read(uri)) {
    std::vector<ResourceContents> contents;
    contents.push_back(std::move(*file));
    return contents;
  }
  if (resources != nullptr) {
    return resources->Read(uri);
  }
  return Unexpected(
      Error{.code = ErrorCode::kNotFound,
            .message = std::format("No resource or skill file has the URI '{}'", uri)});
}

void Server::Impl::AddPromptMethods() {
  const auto offered = [this] { return !prompts.Empty(); };
  methods.Add(
      "prompts/list",
      {.kind = ResultKind::kCacheable,
       .handler = [this](const RequestContext& context) { return ListPrompts(context, prompts); },
       .available = offered});
  methods.Add(
      "prompts/get",
      {.handler = [this](const RequestContext& context) { return GetPrompt(context, prompts); },
       .available = offered});
}

std::optional<std::string> Server::Impl::Handle(Message message) const {
  if (auto* request = std::get_if<Request>(&message)) {
    LogDebug(kLogCategory, "Request {} '{}'", request->id.ToString(), request->method);
    return Serialize(Dispatch(methods, std::move(*request), implementation));
  }
  if (const auto* notification = std::get_if<Notification>(&message)) {
    HandleNotification(*notification);
    return std::nullopt;
  }
  LogDebug(kLogCategory, "Ignoring a response; this server sends no requests");
  return std::nullopt;
}

Server::Server(ServerInfo info) : impl_(std::make_unique<Impl>(std::move(info))) {}

Server::Server(Server&&) noexcept = default;

Server& Server::operator=(Server&&) noexcept = default;

Server::~Server() = default;

Expected<void> Server::AddTool(Tool tool) {
  return impl_->tools.Add(std::move(tool));
}

void Server::SetResourceProvider(std::unique_ptr<ResourceProvider> provider) {
  impl_->resources = std::move(provider);
}

Expected<void> Server::AddSkill(const Skill& skill) {
  return impl_->skills.Add(skill);
}

Expected<void> Server::AddPrompt(Prompt prompt) {
  return impl_->prompts.Add(std::move(prompt));
}

std::optional<std::string> Server::HandleLine(std::string_view line) {
  if (Trim(line).empty()) {
    return std::nullopt;
  }
  Expected<Message, MessageError> message = ParseMessage(line);
  if (!message) {
    MessageError& refusal = message.error();
    LogWarn(kLogCategory, "Refused a message: {}", refusal.error.message);
    return Serialize(ErrorResponse(std::move(refusal.id), std::move(refusal.error)));
  }
  return impl_->Handle(std::move(message).value());
}

Expected<void> Server::Run(Transport& transport) {
  LogInfo(kLogCategory, "{} {} is serving MCP", impl_->info.name, impl_->info.version);
  while (true) {
    const ReadResult read = transport.Read();
    std::optional<std::string> reply;
    if (read.status == ReadStatus::kEnd) {
      LogInfo(kLogCategory, "The input ended; stopping");
      return {};
    }
    if (read.status == ReadStatus::kOversized) {
      reply = OversizedReply(read.limit);
    } else {
      reply = HandleLine(read.line);
    }
    if (reply) {
      if (Expected<void> written = transport.Write(*reply); !written) {
        LogError(kLogCategory, "{}", written.error().message);
        return written;
      }
    }
  }
}

}  // namespace dsb::mcp
