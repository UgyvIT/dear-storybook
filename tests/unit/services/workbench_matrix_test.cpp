#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/core/host_adapter.h"
#include "dsb/core/mode.h"
#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"

namespace dsb::services {
namespace {

std::vector<std::string> Modes(const MatrixResult& result) {
  std::vector<std::string> modes;
  modes.reserve(result.cells.size());
  for (const MatrixCell& cell : result.cells) {
    modes.push_back(cell.mode);
  }
  return modes;
}

class WorkbenchMatrixTest : public ::testing::Test {
 protected:
  WorkbenchMatrixTest() : service_(stories_.Get(), nullptr, Config()) {}

  static ProjectConfig Config() {
    ProjectConfig config;
    config.default_modes = {"dark", "light"};
    return config;
  }

  // The matrix; the test fails if there is none.
  [[nodiscard]] MatrixResult Matrix(const MatrixParams& params) const {
    Expected<MatrixResult> result = service_.RenderMatrix(params);
    if (!result) {
      ADD_FAILURE() << result.error().ToString();
      return {};
    }
    return std::move(result).value();
  }

  dsb::testing::FixtureStorybook stories_;
  WorkbenchService service_;
};

TEST_F(WorkbenchMatrixTest, UsesTheStorysTestModesByDefault) {
  const MatrixResult result = Matrix({.story = "display-status-badge--long-text"});
  EXPECT_EQ(result.story, "display-status-badge--long-text");
  EXPECT_EQ(Modes(result), (std::vector<std::string>{"dark,normal,100", "light,compact,100"}));
  EXPECT_FALSE(result.sheet.Empty());
}

TEST_F(WorkbenchMatrixTest, FallsBackToTheProjectsModes) {
  EXPECT_EQ(Modes(Matrix({.story = "display-status-badge--default"})),
            (std::vector<std::string>{"dark,normal,100", "light,normal,100"}));
}

// A host whose themes are not "dark" and "light".
class DayNightAdapter final : public HostAdapter {
 public:
  void ApplyMode(const Mode& /*mode*/) override {}
  void LoadFonts(float /*scale*/) override {}
  [[nodiscard]] ModeSpace Modes() const override {
    ModeSpace space;
    space.themes = {"day", "night"};
    return space;
  }
};

// Nobody typed the project's default modes: an error in them says where they come from.
TEST_F(WorkbenchMatrixTest, SaysWhenTheProjectsModesDoNotFitTheHost) {
  const WorkbenchService service(stories_.Get(), std::make_unique<DayNightAdapter>(), Config());
  const Expected<MatrixResult> result =
      service.RenderMatrix({.story = "display-status-badge--default"});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().context, "/defaultModes");
  EXPECT_EQ(result.error().message.find("The project's default modes do not fit the host: "
                                        "Unknown mode token 'dark'"),
            0U)
      << result.error().message;
  EXPECT_NE(result.error().message.find("Set defaultModes in dearstorybook.json"),
            std::string::npos);
}

TEST_F(WorkbenchMatrixTest, CombinesExpressionsWithAxes) {
  const MatrixResult result = Matrix({.story = "display-status-badge--default",
                                      .modes = {"dark,light"},
                                      .axes = {.scales = "100,150"}});
  EXPECT_EQ(Modes(result), (std::vector<std::string>{"dark,normal,100", "dark,normal,150",
                                                     "light,normal,100", "light,normal,150"}));
  for (const MatrixCell& cell : result.cells) {
    ASSERT_TRUE(cell.metrics.has_value()) << cell.mode;
    EXPECT_FALSE(cell.error.has_value());
  }
}

// An axis list of spaces and commas names no alternative, as an empty one, so the story keeps
// its own modes: the list used to set them aside for the default mode alone.
TEST_F(WorkbenchMatrixTest, TakesABlankAxisListForNone) {
  for (const std::string_view blank : {" ", " , "}) {
    MatrixParams params{.story = "display-status-badge--long-text"};
    params.axes.themes = blank;
    EXPECT_EQ(Modes(Matrix(params)),
              (std::vector<std::string>{"dark,normal,100", "light,compact,100"}))
        << blank;
  }
}

TEST_F(WorkbenchMatrixTest, RefusesModeExpressionsThatAreAllBlank) {
  const Expected<MatrixResult> result =
      service_.RenderMatrix({.story = "display-status-badge--long-text", .modes = {""}});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().context, "modes");
}

TEST_F(WorkbenchMatrixTest, LaysTheSheetOutInTheGivenColumns) {
  const MatrixParams params{.story = "display-status-badge--default", .modes = {"dark,light"}};
  MatrixParams stacked = params;
  stacked.columns = 1;
  const Image wide = Matrix(params).sheet;
  const Image tall = Matrix(stacked).sheet;
  EXPECT_GT(wide.Width(), tall.Width());
  EXPECT_LT(wide.Height(), tall.Height());
}

TEST_F(WorkbenchMatrixTest, RecordsAFailingModeAndRendersTheRest) {
  const MatrixResult result =
      Matrix({.story = "layout-card--default", .modes = {"dark"}, .axes = {.scales = "100,200"}});
  ASSERT_EQ(result.cells.size(), 2U);
  EXPECT_TRUE(result.cells[0].metrics.has_value());
  EXPECT_FALSE(result.cells[1].metrics.has_value());
  const Error error = result.cells[1].error.value_or(Error{});
  EXPECT_NE(error.message.find("cards are not drawn"), std::string::npos) << error.message;
  EXPECT_FALSE(result.sheet.Empty());
}

TEST_F(WorkbenchMatrixTest, ScalesTheSheetDown) {
  const MatrixResult result = Matrix({.story = "display-status-badge--default",
                                      .modes = {"dark,light"},
                                      .axes = {.scales = "100,200"},
                                      .max_image_side = 256});
  EXPECT_LE(result.sheet.Width(), 256);
  EXPECT_LE(result.sheet.Height(), 256);
}

TEST_F(WorkbenchMatrixTest, RefusesAMistakeInTheSetupOnce) {
  const Expected<MatrixResult> result =
      service_.RenderMatrix({.story = "layout-card--default", .setup = {.state = "hovr"}});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kInvalidArgument);
}

// Args are the same in every mode too: ones that do not fit fail the call with their own error,
// not every cell with a copy of it.
TEST_F(WorkbenchMatrixTest, RefusesArgsThatDoNotFitOnce) {
  const Expected<MatrixResult> result = service_.RenderMatrix(
      {.story = "display-status-badge--default", .setup = {.args = Json{{"txt", "x"}}}});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kInvalidArgument);
  EXPECT_NE(result.error().message.find("txt"), std::string::npos) << result.error().message;
}

// A matrix takes its viewports from the axes; one viewport for every mode would be ignored.
TEST_F(WorkbenchMatrixTest, RefusesAViewportOutsideTheAxes) {
  const Expected<MatrixResult> result =
      service_.RenderMatrix({.story = "layout-card--default", .setup = {.viewport = "phone"}});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kInvalidArgument);
  EXPECT_NE(result.error().message.find("viewports"), std::string::npos) << result.error().message;
}

TEST_F(WorkbenchMatrixTest, RefusesAnInvalidModeExpression) {
  const Expected<MatrixResult> result =
      service_.RenderMatrix({.story = "layout-card--default", .modes = {"dark,sepia"}});
  ASSERT_FALSE(result);
  EXPECT_NE(result.error().message.find("sepia"), std::string::npos);
}

}  // namespace
}  // namespace dsb::services
