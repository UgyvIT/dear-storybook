#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/mcp/json_rpc.h"

#include "prompt_texts.h"
#include "support/mcp_client.h"
#include "workbench_server.h"

namespace dsb::mcp_tools {
namespace {

using mcp::testing::Call;
using mcp::testing::CallError;
using testing::WorkbenchServerTest;

bool Contains(const std::string& text, std::string_view part) {
  return text.find(part) != std::string::npos;
}

class PromptsTest : public WorkbenchServerTest {
 protected:
  PromptsTest() = default;
  explicit PromptsTest(const WorkbenchToolOptions& options) : WorkbenchServerTest(options) {}

  // The text of the single user message the prompt renders.
  [[nodiscard]] std::string Text(std::string_view prompt, const Json& arguments) {
    const Json result = Call(Server(), "prompts/get", {{"name", prompt}, {"arguments", arguments}});
    const Json& messages = result.at("messages");
    EXPECT_EQ(messages.size(), 1U);
    EXPECT_EQ(messages.at(0).at("role"), "user");
    return messages.at(0).at("content").at("text").get<std::string>();
  }

  // The message of a prompts/get call the prompt refused as invalid params.
  [[nodiscard]] std::string Refusal(std::string_view prompt, const Json& arguments) {
    const Json error =
        CallError(Server(), "prompts/get", {{"name", prompt}, {"arguments", arguments}});
    EXPECT_EQ(error.at("code"), mcp::kInvalidParams) << error.dump();
    return error.at("message").get<std::string>();
  }
};

class WritablePromptsTest : public PromptsTest {
 protected:
  WritablePromptsTest() : PromptsTest({.allow_write = true}) {}
};

const Json& NewMeter() {
  static const Json kArguments = {{"name", "Progress meter"},
                                  {"category", "Display"},
                                  {"description", "Shows how far a job is."}};
  return kArguments;
}

TEST_F(PromptsTest, ListsThePromptsWithTheirArguments) {
  const Json prompts = Call(Server(), "prompts/list").at("prompts");
  ASSERT_EQ(prompts.size(), 3U);
  EXPECT_EQ(prompts.at(0).at("name"), "new_component");
  EXPECT_EQ(prompts.at(0).at("arguments").size(), 3U);
  EXPECT_EQ(prompts.at(1).at("name"), "review_component");
  EXPECT_EQ(prompts.at(1).at("arguments").at(0).at("required"), true);
  EXPECT_EQ(prompts.at(2).at("name"), "describe_visual_change");
  EXPECT_EQ(prompts.at(2).at("arguments").at(0).value("required", false), false);
}

TEST_F(PromptsTest, AsksForANewComponentTheConventionsWay) {
  const std::string text = Text("new_component", NewMeter());
  EXPECT_TRUE(
      text.starts_with("Create a new component for this storybook: Display/Progress "
                       "meter.\n\nWhat it is for: Shows how far a job is.\n"))
      << text;
  EXPECT_TRUE(Contains(text, "`ProgressMeterProps`")) << text;
  EXPECT_TRUE(Contains(text, "`ProgressMeter.stories.cpp`")) << text;
  // By id: a title glob would take in "Display/Progress meter/Bar" too.
  EXPECT_TRUE(Contains(text, "run_tests with the filter \"display-progress-meter--*\"")) << text;
  EXPECT_TRUE(Contains(text,
                       "Match the components already in Display: read "
                       "dsb://components/{id} for display-status-badge."))
      << text;
  EXPECT_TRUE(Contains(text, "dearstorybook test --update-baselines")) << text;
  EXPECT_FALSE(Contains(text, "accept_baseline")) << text;
}

TEST_F(PromptsTest, PointsANewCategoryAtTheExistingOnes) {
  Json arguments = NewMeter();
  arguments["category"] = "Feedback";
  EXPECT_TRUE(Contains(Text("new_component", arguments),
                       "Feedback is a new category (the storybook has Display, Layout)"));
}

TEST_F(PromptsTest, RefusesAComponentThatExists) {
  Json arguments = NewMeter();
  arguments["name"] = "Status badge";
  EXPECT_EQ(Refusal("new_component", arguments),
            "Display/Status badge already exists as display-status-badge; review it with "
            "review_component");
}

// Its id would be the badge's: the registry would refuse the storybook at its next start.
TEST_F(PromptsTest, RefusesAComponentWhoseIdExists) {
  Json arguments = NewMeter();
  arguments["name"] = "Status Badge!";
  EXPECT_EQ(Refusal("new_component", arguments),
            "Display/Status badge already exists as display-status-badge; review it with "
            "review_component");
}

TEST_F(PromptsTest, RefusesNamesThatBreakTheTitle) {
  Json slash = NewMeter();
  slash["name"] = "Progress/meter";
  EXPECT_TRUE(Contains(Refusal("new_component", slash), "'name' may not contain '/' or ','"));
  Json comma = NewMeter();
  comma["category"] = "Display,Layout";
  EXPECT_TRUE(Contains(Refusal("new_component", comma), "'category' may not contain ','"));
  Json blank = NewMeter();
  blank["description"] = "  ";
  EXPECT_EQ(Refusal("new_component", blank), "'description' must not be empty");
}

// The name becomes the C++ type name, which keeps only ASCII letters and digits: "!!!" would
// give none, "3D view" one starting with a digit, and "Jelölőnégyzet" "JelLNgyzet".
TEST_F(PromptsTest, RefusesNamesThatMakeNoTypeName) {
  for (const char* const name : {"!!!", "3D view", "Jel\xC3\xB6l\xC5\x91n\xC3\xA9gyzet"}) {
    Json arguments = NewMeter();
    arguments["name"] = name;
    EXPECT_TRUE(Contains(Refusal("new_component", arguments), "'name' becomes the C++ type name"))
        << name;
  }
}

// Each level of the category names one: "Display/" would make the title "Display//Meter".
TEST_F(PromptsTest, RefusesACategoryWithAnEmptyLevel) {
  for (const char* const category : {"Display/", "/Display", "Inputs// Numeric", "Inputs/ /x"}) {
    Json arguments = NewMeter();
    arguments["category"] = category;
    EXPECT_TRUE(Contains(Refusal("new_component", arguments), "'category' has an empty level"))
        << category;
  }
}

TEST_F(PromptsTest, AsksForAReviewWithTheComponentsDocs) {
  const std::string text = Text("review_component", {{"component", "Layout/Card"}});
  EXPECT_TRUE(text.starts_with("Review the component Layout/Card (layout-card)")) << text;
  EXPECT_TRUE(Contains(text, "For each story (layout-card--default)")) << text;
  EXPECT_TRUE(Contains(text, "run_tests with the filter \"layout-card--*\"")) << text;
  const auto docs = Service().ComponentDocs("layout-card");
  ASSERT_TRUE(docs);
  EXPECT_TRUE(text.ends_with(*docs)) << text;
}

TEST_F(PromptsTest, LooksInTheStorybooksOwnModes) {
  const std::string looks = RenderMatrixCall(Service().Modes());
  EXPECT_TRUE(Contains(Text("new_component", NewMeter()), looks)) << looks;
  EXPECT_TRUE(Contains(Text("review_component", {{"component", "Layout/Card"}}), looks)) << looks;
}

// A host adapter with themes of its own: render_matrix would refuse "dark" and "light".
TEST(PromptTexts, NameTheThemesAndScalesTheStorybookHas) {
  const ModeSpace modes{.themes = {"day", "night"}, .scales = {100, 175}};
  for (const std::string& text :
       {NewComponentText({.title = "Display/Meter", .name = "Meter", .modes = modes}),
        ReviewComponentText({.id = "display-meter", .title = "Display/Meter", .modes = modes})}) {
    EXPECT_TRUE(
        Contains(text, R"(render_matrix with themes ["day", "night"] and scales ["100", "175"])"))
        << text;
    EXPECT_FALSE(Contains(text, "\"dark\"")) << text;
  }
}

// The list is passed on as JSON, so a host's theme name with a quote in it must not end it.
TEST(PromptTexts, EscapesWhatTheyListAsJson) {
  const std::string list = JsonList({"high\"contrast", "back\\slash"});
  EXPECT_EQ(list, R"(["high\"contrast", "back\\slash"])");
  EXPECT_EQ(Json::parse(list), Json({"high\"contrast", "back\\slash"}));
}

// As new_component and describe_visual_change take theirs: a client may pad what it was given.
TEST_F(PromptsTest, ReviewsAComponentNamedWithSpacesAround) {
  EXPECT_TRUE(Text("review_component", {{"component", " layout-card\n"}})
                  .starts_with("Review the component Layout/Card (layout-card)"));
}

TEST_F(PromptsTest, SuggestsTheComponentMeantByAReview) {
  EXPECT_TRUE(Contains(Refusal("review_component", {{"component", "layout-crad"}}), "layout-card"));
}

TEST_F(PromptsTest, AsksToDescribeTheVisualChanges) {
  const std::string everything = Text("describe_visual_change", Json::object());
  EXPECT_TRUE(everything.starts_with("Describe how the stories now look different")) << everything;
  EXPECT_TRUE(Contains(everything, R"(Call run_tests with {"kinds":["snapshot"]}.)")) << everything;
  EXPECT_TRUE(Contains(everything, "Do not try to change the baselines")) << everything;
  const std::string some = Text("describe_visual_change", {{"filter", "layout-*"}});
  EXPECT_TRUE(Contains(some, "the stories matching \"layout-*\"")) << some;
  EXPECT_TRUE(Contains(some, R"({"filter":"layout-*","kinds":["snapshot"]})")) << some;
}

// The text quotes the filter as the call after it does, so a quote in it does not end it early.
TEST_F(PromptsTest, QuotesTheFilterOfAVisualChangeAsJson) {
  const std::string text = Text("describe_visual_change", {{"filter", R"(layout-*,"x")"}});
  EXPECT_TRUE(Contains(text, R"(the stories matching "layout-*,\"x\"")")) << text;
}

TEST_F(PromptsTest, RefusesAFilterThatMatchesNothing) {
  EXPECT_EQ(Refusal("describe_visual_change", {{"filter", "Forms/*"}}),
            "No story matches 'Forms/*'");
}

// No filter matches nothing there: the story files were not built into the program.
TEST(EmptyStorybookPrompts, SayTheStorybookHasNoStories) {
  const Registry registry;
  const dsb::testing::TempDir temp;
  const services::WorkbenchService service(registry, nullptr, testing::TestProject(temp.Path()));
  mcp::Server server(mcp::testing::TestServerInfo());
  ASSERT_TRUE(RegisterWorkbench(server, service, {}));
  const Json error = CallError(server, "prompts/get",
                               {{"name", "describe_visual_change"}, {"arguments", Json::object()}});
  EXPECT_EQ(error.at("message"),
            "The storybook has no stories; check that its story files are built into it");
}

TEST_F(WritablePromptsTest, MentionsAcceptingBaselinesWhenTheToolIsOffered) {
  EXPECT_TRUE(Contains(Text("new_component", NewMeter()), "record them with accept_baseline"));
  EXPECT_TRUE(Contains(Text("describe_visual_change", Json::object()),
                       "Accept a baseline with accept_baseline only after the user confirms"));
}

}  // namespace
}  // namespace dsb::mcp_tools
