#include <memory>
#include <string>
#include <utility>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/core/host_adapter.h"
#include "dsb/core/mode.h"
#include "dsb/describe/json_codec.h"
#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"

namespace dsb::services {
namespace {

class WorkbenchSessionTest : public ::testing::Test {
 protected:
  WorkbenchSessionTest() : service_(stories_.Get(), nullptr, ProjectConfig{}) {}

  // The session; the test fails if there is none.
  [[nodiscard]] std::unique_ptr<harness::StorySession> Open(const SessionParams& params) const {
    Expected<std::unique_ptr<harness::StorySession>> session = service_.OpenSession(params);
    if (!session) {
      ADD_FAILURE() << session.error().ToString();
      return nullptr;
    }
    return std::move(session).value();
  }

  // The error of an open that must fail.
  [[nodiscard]] Error Refusal(const SessionParams& params) const {
    const Expected<std::unique_ptr<harness::StorySession>> session = service_.OpenSession(params);
    if (session) {
      ADD_FAILURE() << "opened " << params.story;
      return {};
    }
    return session.error();
  }

  dsb::testing::FixtureStorybook stories_;
  WorkbenchService service_;
};

TEST_F(WorkbenchSessionTest, OpensALiveSessionInTheGivenMode) {
  const auto session = Open({.story = "display-status-badge--warning", .mode = {.theme = "light"}});
  ASSERT_NE(session, nullptr);
  EXPECT_EQ(session->CurrentMode().theme, "light");
  // An auto-sized story measures itself, hidden, in its first frame.
  ASSERT_TRUE(session->Frame());
  ASSERT_TRUE(session->Frame());
  EXPECT_FALSE(session->Capture().Empty());
}

TEST_F(WorkbenchSessionTest, OverridesTheStorysArgs) {
  const auto session =
      Open({.story = "display-status-badge--warning", .args = Json{{"text", "Shipped"}}});
  ASSERT_NE(session, nullptr);
  EXPECT_EQ(describe::ToJson(session->Args().Reflect()).at("text"), "Shipped");
}

TEST_F(WorkbenchSessionTest, RefusesAnUnknownStory) {
  EXPECT_EQ(Refusal({.story = "display-status-badge--missing"}).code, ErrorCode::kNotFound);
}

TEST_F(WorkbenchSessionTest, RefusesAModeTheHostDoesNotOffer) {
  const Error error =
      Refusal({.story = "display-status-badge--default", .mode = {.theme = "sepia"}});
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
  EXPECT_NE(error.message.find("sepia"), std::string::npos) << error.message;
}

TEST_F(WorkbenchSessionTest, DrawsOnABackgroundSpelledInAnotherCase) {
  const auto session = Open({.story = "layout-card--default", .background = "TRANSPARENT"});
  ASSERT_NE(session, nullptr);
  ASSERT_TRUE(session->Frame());  // an auto-sized story measures itself first
  ASSERT_TRUE(session->Frame());
  ASSERT_FALSE(session->Capture().Empty());
  EXPECT_EQ(session->Capture().At(0, 0).a, 0);
}

TEST_F(WorkbenchSessionTest, RefusesAnUnknownBackground) {
  const Error error =
      Refusal({.story = "display-status-badge--default", .background = "checkerboard"});
  EXPECT_NE(error.message.find("Unknown background 'checkerboard'"), std::string::npos)
      << error.message;
}

// A host that draws every story on its own ground offers no backgrounds to pick from.
class NoBackgroundsAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {}
  void LoadFonts(float /*scale*/) override {}
  [[nodiscard]] ModeSpace Modes() const override {
    ModeSpace space;
    space.backgrounds.clear();
    return space;
  }
};

TEST_F(WorkbenchSessionTest, SaysWhenTheHostOffersNoBackgrounds) {
  const WorkbenchService service(stories_.Get(), std::make_unique<NoBackgroundsAdapter>(),
                                 ProjectConfig{});
  const auto session =
      service.OpenSession({.story = "display-status-badge--default", .background = "surface"});
  ASSERT_FALSE(session);
  EXPECT_EQ(session.error().message, "Unknown background 'surface'; the host offers none");
  EXPECT_TRUE(service.OpenSession({.story = "display-status-badge--default"}));
}

TEST_F(WorkbenchSessionTest, RefusesArgsThatDoNotFit) {
  EXPECT_EQ(Refusal({.story = "display-status-badge--default", .args = Json{{"text", 42}}}).code,
            ErrorCode::kInvalidArgument);
}

}  // namespace
}  // namespace dsb::services
