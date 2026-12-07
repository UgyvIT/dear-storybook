#include <filesystem>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "dsb/image/png.h"

#include "cli_harness.h"

namespace dsb::cli {
namespace {

class CliScreenshotUiTest : public ::testing::Test {
 protected:
  // The PNG the run wrote at `name`; the test fails if it cannot be read.
  [[nodiscard]] Image Written(std::string_view name) const {
    Expected<Image> image = ReadPngFile(cli_.WorkingDir() / name);
    if (!image) {
      ADD_FAILURE() << image.error().ToString();
      return {};
    }
    return std::move(image).value();
  }

  testing::CliHarness cli_;
};

// The toolbar's background, at the top-left corner of the workbench; a failure without one.
int Brightness(const Image& image) {
  if (!image.Bounds().Contains(4, 4)) {
    ADD_FAILURE() << "no pixel (4, 4) in an image of " << image.Width() << "x" << image.Height();
    return -1;
  }
  const Rgba8& pixel = image.At(4, 4);
  return (pixel.r + pixel.g + pixel.b) / 3;
}

TEST_F(CliScreenshotUiTest, DrawsTheWorkbenchAtTheGivenSize) {
  const testing::CliRun run = cli_.Run({"screenshot-ui", "--size", "640x400", "-o", "ui/a.png"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  EXPECT_NE(run.out.find("a.png (640x400)"), std::string::npos) << run.out;
  const Image image = Written("ui/a.png");
  EXPECT_EQ(image.Width(), 640);
  EXPECT_EQ(image.Height(), 400);
  EXPECT_LT(Brightness(image), 64);
}

TEST_F(CliScreenshotUiTest, DrawsTheLightThemeAtTwiceTheScale) {
  const testing::CliRun run =
      cli_.Run({"screenshot-ui", "--story", "layout-card--default", "--theme", "light", "--size",
                "640x400", "--scale", "2", "-o", "b.png"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  EXPECT_GT(Brightness(Written("b.png")), 192);
}

TEST_F(CliScreenshotUiTest, OpensTheStoryInTheGivenModeWithItsArgs) {
  const testing::CliRun run = cli_.Run(
      {"screenshot-ui", "--story", "display-status-badge--warning", "--mode", "light,compact",
       "--args", R"({"text":"Shipped"})", "--size", "640x400", "-o", "f.png"});
  ASSERT_EQ(run.exit_code, 0) << run.err;
  EXPECT_EQ(Written("f.png").Width(), 640);
}

TEST_F(CliScreenshotUiTest, RejectsAModeOrArgsItCannotUse) {
  const testing::CliRun mode = cli_.Run({"screenshot-ui", "--mode", "purple", "-o", "g.png"});
  EXPECT_NE(mode.exit_code, 0);
  EXPECT_NE(mode.err.find("'purple'"), std::string::npos) << mode.err;
  const testing::CliRun args = cli_.Run({"screenshot-ui", "--args", "{\"text\":", "-o", "h.png"});
  EXPECT_NE(args.exit_code, 0);
  EXPECT_NE(args.err.find("Invalid --args JSON"), std::string::npos) << args.err;
  EXPECT_FALSE(std::filesystem::exists(cli_.WorkingDir() / "g.png"));
  EXPECT_FALSE(std::filesystem::exists(cli_.WorkingDir() / "h.png"));
}

// Props that do not fit the story used to reach the window, which showed them as an error
// inside it (and screenshot-ui drew that error and succeeded); they fail the command instead.
TEST_F(CliScreenshotUiTest, RejectsArgsTheStoryDoesNotTake) {
  const testing::CliRun unknown =
      cli_.Run({"screenshot-ui", "--story", "display-status-badge--warning", "--args",
                R"({"txet":"Shipped"})", "-o", "i.png"});
  EXPECT_EQ(unknown.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(unknown.err.find("'txet'"), std::string::npos) << unknown.err;
  const testing::CliRun without_story =
      cli_.Run({"screenshot-ui", "--args", R"({"text":"Shipped"})", "-o", "j.png"});
  EXPECT_EQ(without_story.exit_code, ToInt(ExitCode::kRuntimeError));
  EXPECT_NE(without_story.err.find("--story"), std::string::npos) << without_story.err;
  // Not "the story it showed last": screenshot-ui restores none.
  EXPECT_EQ(without_story.err.find("last"), std::string::npos) << without_story.err;
  EXPECT_FALSE(std::filesystem::exists(cli_.WorkingDir() / "i.png"));
  EXPECT_FALSE(std::filesystem::exists(cli_.WorkingDir() / "j.png"));
}

TEST_F(CliScreenshotUiTest, RejectsASizeThatIsNotWxH) {
  const testing::CliRun run = cli_.Run({"screenshot-ui", "--size", "wide", "-o", "c.png"});
  EXPECT_NE(run.exit_code, 0);
  EXPECT_NE(run.err.find("WxH"), std::string::npos) << run.err;
}

TEST_F(CliScreenshotUiTest, RejectsAnUnknownStory) {
  const testing::CliRun run = cli_.Run({"screenshot-ui", "--story", "nope", "-o", "d.png"});
  EXPECT_NE(run.exit_code, 0);
  EXPECT_NE(run.err.find("nope"), std::string::npos) << run.err;
}

TEST_F(CliScreenshotUiTest, RejectsASizeTheScreenshotCannotDraw) {
  const testing::CliRun run = cli_.Run({"screenshot-ui", "--size", "0x400", "-o", "e.png"});
  EXPECT_NE(run.exit_code, 0);
  EXPECT_NE(run.err.find("0 x 400"), std::string::npos) << run.err;
}

}  // namespace
}  // namespace dsb::cli
