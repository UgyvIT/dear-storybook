#include "panels/save_story_dialog.h"

#include <algorithm>
#include <filesystem>
#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/base/file_io.h"
#include "dsb/services/workbench_service.h"

#include "support/fixture_storybook.h"
#include "support/scripted_input.h"
#include "support/temp_dir.h"
#include "ui_harness.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

const ImGuiWindow* Dialog() {
  const ImGuiWindow* window = ImGui::FindWindowByName("Save as story");
  return window != nullptr && window->Active ? window : nullptr;
}

// The dialog opened over an empty window `width` by `height`.
class SaveStoryDialogTest : public ::testing::Test {
 protected:
  SaveStoryDialogTest(int width, int height)
      : ui_(ChromeTheme::kDark, width, height),
        service_(stories_.Get(), nullptr, services::ProjectConfig{}),
        input_(ui_.Fixture(), UiHarness::InPanel([this] { dialog_.Draw(ui_.Get(), service_); })) {}

  void Open() {
    dialog_.Open("display-status-badge--warning", Json::object());
    input_.Frames(3);
  }

  // The scrolling area of the code preview.
  static const ImGuiWindow* Code() {
    for (const ImGuiWindow* window : GImGui->Windows) {
      if (window->Active && window->ParentWindow == Dialog()
          && std::string_view(window->Name).find("##code") != std::string_view::npos) {
        return window;
      }
    }
    return nullptr;
  }

  // Every item of the dialog's last frame lies inside it.
  static void ExpectWithin(const ImGuiWindow& window, float width, float height) {
    EXPECT_GE(window.Pos.x, 0.0F);
    EXPECT_GE(window.Pos.y, 0.0F);
    EXPECT_LE(window.Pos.x + window.Size.x, width);
    EXPECT_LE(window.Pos.y + window.Size.y, height);
    EXPECT_LE(window.ContentSize.x, window.ContentRegionRect.GetWidth() + 0.5F)
        << "nothing drawn past its right edge";
  }

  UiHarness ui_;
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  SaveStoryDialog dialog_;
  dsb::testing::ScriptedInput input_;
};

class SaveStoryDialogOnAPhone : public SaveStoryDialogTest {
 protected:
  SaveStoryDialogOnAPhone() : SaveStoryDialogTest(kWidth, kHeight) {}
  static constexpr int kWidth = 390;
  static constexpr int kHeight = 660;
  static constexpr float kShort = 220.0F;  // less than the dialog needs
};

TEST_F(SaveStoryDialogOnAPhone, FitsTheScreen) {
  Open();
  const ImGuiWindow* dialog = Dialog();
  ASSERT_NE(dialog, nullptr);
  ExpectWithin(*dialog, kWidth, kHeight);
  input_.Type("Waiting again");  // the name field has the keyboard
  input_.Frames(2);
  ExpectWithin(*dialog, kWidth, kHeight);
}

TEST_F(SaveStoryDialogOnAPhone, StaysInsideAShortWindow) {
  ImGui::GetIO().DisplaySize = ImVec2(static_cast<float>(kWidth), kShort);  // the keyboard is up
  Open();
  const ImGuiWindow* dialog = Dialog();
  ASSERT_NE(dialog, nullptr);
  EXPECT_GE(dialog->Pos.y, 0.0F);
  EXPECT_LE(dialog->Pos.y + dialog->Size.y, kShort);
}

TEST_F(SaveStoryDialogOnAPhone, WrapsTheLinesOfCodeTooLongForIt) {
  ImGui::SetClipboardText("");
  Open();
  input_.Type("Waiting again");
  input_.Frames(2);
  const ImGuiWindow* code = Code();
  ASSERT_NE(code, nullptr);
  input_.Tab(2);  // Copy code
  input_.Press(ImGuiKey_Enter);
  const std::string_view copied = ImGui::GetClipboardText();
  ASSERT_FALSE(copied.empty());
  const auto lines = static_cast<float>(std::ranges::count(copied, '\n') + 1);
  // Its rows outnumber the lines: the end of a long line shows on the next row.
  const float rows = (code->ContentSize.y - ImGui::GetStyle().FramePadding.y) / code->FontRefSize;
  EXPECT_GE(rows, lines + 1.0F) << copied;
}

TEST_F(SaveStoryDialogOnAPhone, EscapeClosesIt) {
  Open();
  input_.Press(ImGuiKey_Escape);
  input_.Frames(2);
  EXPECT_EQ(Dialog(), nullptr);
}

class SaveStoryDialogOnADesktop : public SaveStoryDialogTest {
 protected:
  SaveStoryDialogOnADesktop() : SaveStoryDialogTest(1280, 800) {}
};

TEST_F(SaveStoryDialogOnADesktop, KeepsItsWidthAndSitsInTheMiddle) {
  Open();
  const ImGuiWindow* dialog = Dialog();
  ASSERT_NE(dialog, nullptr);
  EXPECT_FLOAT_EQ(dialog->Size.x, 460.0F + (2.0F * 16.0F));
  EXPECT_NEAR(dialog->Pos.x + (dialog->Size.x * 0.5F), 640.0F, 1.0F);
  EXPECT_NEAR(dialog->Pos.y + (dialog->Size.y * 0.5F), 400.0F, 1.0F);
}

TEST_F(SaveStoryDialogOnADesktop, CopyCodeCopiesTheStoryAsPreviewed) {
  ImGui::SetClipboardText("");
  Open();
  input_.Type("Waiting again");
  input_.Frames(2);
  input_.Tab(2);  // past the code to Copy code: the fixture has no file to append to
  input_.Press(ImGuiKey_Enter);
  const std::string_view copied = ImGui::GetClipboardText();
  EXPECT_NE(copied.find("\"Waiting again\""), std::string_view::npos) << copied;
}

TEST_F(SaveStoryDialogOnADesktop, ANameItCannotUseLeavesNothingToCopy) {
  ImGui::SetClipboardText("");
  Open();
  input_.Type("Warning");  // the name of a story the component has
  input_.Frames(2);
  input_.Tab(1);  // the reason replaces the code, and Copy code is off: on to Cancel
  input_.Press(ImGuiKey_Enter);
  input_.Frames(2);
  EXPECT_EQ(Dialog(), nullptr);
  EXPECT_STREQ(ImGui::GetClipboardText(), "");
}

// The dialog over a story file it may append to: the fixture storybook declared in
// <temp>/stories/badge.stories.cpp, with storiesDir set to <temp>/stories.
class SaveStoryDialogAppendTest : public ::testing::Test {
 protected:
  SaveStoryDialogAppendTest()
      : stories_(WriteStoryFile(temp_.Path())),
        service_(stories_.Get(), nullptr, Project(temp_.Path())),
        input_(ui_.Fixture(), UiHarness::InPanel([this] { dialog_.Draw(ui_.Get(), service_); })) {}

  [[nodiscard]] std::filesystem::path StoryFile() const {
    return temp_.Path() / "stories" / "badge.stories.cpp";
  }

  static std::filesystem::path WriteStoryFile(const std::filesystem::path& root) {
    const std::filesystem::path file = root / "stories" / "badge.stories.cpp";
    std::filesystem::create_directories(file.parent_path());
    EXPECT_TRUE(WriteFileAtomic(file, "// Status badge stories\n"));
    return file;
  }

  static services::ProjectConfig Project(const std::filesystem::path& root) {
    services::ProjectConfig config;
    config.root = root;
    config.stories_dir = root / "stories";
    return config;
  }

  dsb::testing::TempDir temp_;
  UiHarness ui_{ChromeTheme::kDark, 1280, 800};
  dsb::testing::FixtureStorybook stories_;
  services::WorkbenchService service_;
  SaveStoryDialog dialog_;
  dsb::testing::ScriptedInput input_;
};

TEST_F(SaveStoryDialogAppendTest, ReportsTheSaveOnlyForTheStoryItSavedFrom) {
  dialog_.Open("display-status-badge--warning", Json::object());
  input_.Frames(3);
  input_.Type("Waiting again");
  input_.Frames(2);
  input_.Tab(2);  // past the code to Append to file
  input_.Press(ImGuiKey_Enter);
  input_.Frames(2);
  EXPECT_EQ(Dialog(), nullptr);
  EXPECT_NE(ReadTextFile(StoryFile()).value_or(std::string()).find("\"Waiting again\""),
            std::string::npos);
  EXPECT_TRUE(
      dialog_.LastSaved("display-status-badge--warning").starts_with("Saved 'Waiting again'"))
      << dialog_.LastSaved("display-status-badge--warning");
  EXPECT_TRUE(dialog_.LastSaved("layout-card--default").empty());
}

}  // namespace
}  // namespace dsb::app_ui
