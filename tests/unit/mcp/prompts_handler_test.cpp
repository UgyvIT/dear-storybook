// prompts/list and prompts/get through the server, plus the prompt registration rules.

#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/mcp/json_rpc.h"
#include "dsb/mcp/prompt.h"
#include "dsb/mcp/server.h"

#include "support/mcp_client.h"

namespace dsb::mcp {
namespace {

using testing::Call;
using testing::CallError;

Expected<PromptResult> RenderReview(const PromptArguments& arguments) {
  std::string text = "Review " + arguments.at("component");
  if (const auto focus = arguments.find("focus"); focus != arguments.end()) {
    text += " with a focus on " + focus->second;
  }
  return PromptResult{
      .description = "Component review",
      .messages = {
          {.role = PromptMessage::Role::kUser, .content = ContentBlock::Text(text)},
          {.role = PromptMessage::Role::kAssistant, .content = ContentBlock::Image({1, 2, 3})}}};
}

Prompt ReviewPrompt() {
  return Prompt{
      .name = "review_component",
      .title = "Review a component",
      .description = "Checks a component in every mode",
      .arguments = {{.name = "component", .description = "Component id", .required = true},
                    {.name = "focus", .title = "Focus"}},
      .handler = RenderReview};
}

Prompt FailingPrompt(std::string name, ErrorCode code) {
  return Prompt{.name = std::move(name),
                .handler = [code](const PromptArguments&) -> Expected<PromptResult> {
                  return MakeError(code, "Cannot render", "/x");
                }};
}

class PromptsHandlerTest : public ::testing::Test {
 protected:
  PromptsHandlerTest() { EXPECT_TRUE(server_.AddPrompt(ReviewPrompt())); }

  [[nodiscard]] Json Get(Json arguments) {
    return Call(server_, "prompts/get",
                {{"name", "review_component"}, {"arguments", std::move(arguments)}});
  }

  [[nodiscard]] Json GetError(Json arguments) {
    return CallError(server_, "prompts/get",
                     {{"name", "review_component"}, {"arguments", std::move(arguments)}});
  }

  Server server_{testing::TestServerInfo()};
};

TEST(PromptsCapability, HidesPromptMethodsUntilAPromptIsRegistered) {
  Server server(testing::TestServerInfo());
  EXPECT_EQ(CallError(server, "prompts/list").at("code"), kMethodNotFound);
  EXPECT_FALSE(Call(server, "server/discover").at("capabilities").contains("prompts"));
  ASSERT_TRUE(server.AddPrompt(ReviewPrompt()));
  EXPECT_EQ(Call(server, "server/discover").at("capabilities").at("prompts"), Json::object());
}

TEST_F(PromptsHandlerTest, ListsPromptsWithTheirArguments) {
  ASSERT_TRUE(server_.AddPrompt(FailingPrompt("plain", ErrorCode::kInternal)));
  const Json result = Call(server_, "prompts/list");
  EXPECT_EQ(result.at("prompts"),
            (Json{{{"name", "review_component"},
                   {"title", "Review a component"},
                   {"description", "Checks a component in every mode"},
                   {"arguments",
                    {{{"name", "component"}, {"description", "Component id"}, {"required", true}},
                     {{"name", "focus"}, {"title", "Focus"}, {"required", false}}}}},
                  {{"name", "plain"}}}));
  EXPECT_EQ(result.at("ttlMs"), 0);
  EXPECT_EQ(CallError(server_, "prompts/list", {{"cursor", "1"}}).at("code"), kInvalidParams);
}

TEST_F(PromptsHandlerTest, RendersAPromptFromItsArguments) {
  const Json result = Get({{"component", "display-badge"}, {"focus", "contrast"}});
  EXPECT_EQ(result.at("description"), "Component review");
  EXPECT_EQ(
      result.at("messages"),
      (Json{{{"role", "user"},
             {"content",
              {{"type", "text"}, {"text", "Review display-badge with a focus on contrast"}}}},
            {{"role", "assistant"},
             {"content", {{"type", "image"}, {"data", "AQID"}, {"mimeType", "image/png"}}}}}));
  EXPECT_EQ(result.at("resultType"), "complete");
  EXPECT_FALSE(result.contains("ttlMs"));
}

TEST_F(PromptsHandlerTest, LeavesOptionalArgumentsOut) {
  EXPECT_EQ(Get({{"component", "card"}}).at("messages")[0].at("content").at("text"), "Review card");
}

TEST_F(PromptsHandlerTest, RefusesAMissingRequiredArgument) {
  for (const Json& arguments : {Json{{"focus", "x"}}, Json::object(), Json()}) {
    const Json error = GetError(arguments);
    EXPECT_EQ(error.at("code"), kInvalidParams);
    EXPECT_EQ(error.at("message"),
              "Missing required argument 'component' of prompt 'review_component'");
    EXPECT_EQ(error.at("data"), (Json{{"context", "/params/arguments/component"}}));
  }
}

TEST_F(PromptsHandlerTest, RefusesAnUnknownArgumentWithASuggestion) {
  const Json error = GetError({{"component", "card"}, {"focsu", "x"}});
  EXPECT_EQ(error.at("code"), kInvalidParams);
  EXPECT_EQ(error.at("message"), "Unknown argument 'focsu'; did you mean 'focus'?");
  EXPECT_EQ(error.at("data"), (Json{{"context", "/params/arguments/focsu"}}));
}

TEST_F(PromptsHandlerTest, RefusesArgumentValuesThatAreNotStrings) {
  const Json error = GetError({{"component", 5}});
  EXPECT_EQ(error.at("code"), kInvalidParams);
  EXPECT_EQ(error.at("message"), "Expected a string for argument 'component', got integer");
  EXPECT_EQ(GetError(Json::array({"card"})).at("code"), kInvalidParams);
}

TEST_F(PromptsHandlerTest, RefusesAMissingOrUnknownName) {
  EXPECT_EQ(CallError(server_, "prompts/get", Json::object()).at("message"),
            "Missing required 'name'");
  const Json unknown = CallError(server_, "prompts/get", {{"name", "review_componnet"}});
  EXPECT_EQ(unknown.at("code"), kInvalidParams);
  EXPECT_EQ(unknown.at("message"),
            "Unknown prompt 'review_componnet'; did you mean 'review_component'?");
}

TEST_F(PromptsHandlerTest, MapsRenderingErrors) {
  ASSERT_TRUE(server_.AddPrompt(FailingPrompt("missing", ErrorCode::kNotFound)));
  ASSERT_TRUE(server_.AddPrompt(FailingPrompt("broken", ErrorCode::kIo)));
  const Json missing = CallError(server_, "prompts/get", {{"name", "missing"}});
  EXPECT_EQ(missing.at("code"), kInvalidParams);
  EXPECT_EQ(missing.at("data"), (Json{{"context", "/x"}}));
  EXPECT_EQ(CallError(server_, "prompts/get", {{"name", "broken"}}).at("code"), kInternalError);
}

TEST(PromptRegistry, RefusesInvalidPrompts) {
  PromptRegistry registry;
  ASSERT_TRUE(registry.Add(ReviewPrompt()));
  EXPECT_FALSE(registry.Add(ReviewPrompt()));
  EXPECT_FALSE(registry.Add(FailingPrompt("", ErrorCode::kInternal)));
  EXPECT_FALSE(registry.Add(Prompt{.name = "idle", .handler = nullptr}));
  Prompt unnamed = FailingPrompt("unnamed", ErrorCode::kInternal);
  unnamed.arguments = {{.name = ""}};
  EXPECT_FALSE(registry.Add(std::move(unnamed)));
  Prompt repeated = FailingPrompt("repeated", ErrorCode::kInternal);
  repeated.arguments = {{.name = "a"}, {.name = "b"}, {.name = "a"}};
  const Expected<void> refused = registry.Add(std::move(repeated));
  ASSERT_FALSE(refused);
  EXPECT_EQ(refused.error().message, "Prompt 'repeated' declares the argument 'a' twice");
  EXPECT_EQ(registry.Names(), (std::vector<std::string_view>{"review_component"}));
  EXPECT_EQ(registry.Find("nope"), nullptr);
}

}  // namespace
}  // namespace dsb::mcp
