#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/TextField.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;
using testing::Height;
using testing::Width;

// Draws one field without a label and keeps its value in a string, as a caller does.
class TextFieldTest : public ::testing::Test {
 protected:
  TextFieldTest() : harness_([this] { Draw(); }) { props_.label = {}; }

  void Draw() {
    props_.value = value_;
    const TextFieldResult result = TextField("##field", props_);
    if (result.changed) {
      value_ = std::string(result.value);
      ++changes_;
    }
  }

  void TypeIntoField(std::string_view text) {
    harness_.Input().Frames(2);
    harness_.Input().Click(harness_.LastItem().Centre());
    harness_.Input().Type(text);
    harness_.Input().Frames(1);
  }

  TextFieldProps props_;
  std::string value_;
  int changes_ = 0;
  ComponentHarness harness_;
};

TEST_F(TextFieldTest, ReportsTypedText) {
  TypeIntoField("Northwind");
  EXPECT_EQ(value_, "Northwind");
  EXPECT_GT(changes_, 0);
}

TEST_F(TextFieldTest, AppendsToTheValueItShows) {
  value_ = "North";
  harness_.Input().Frames(2);
  harness_.Input().Click(harness_.LastItem().Centre());
  harness_.Input().Press(ImGuiKey_End);
  harness_.Input().Type("wind");
  harness_.Input().Frames(1);
  EXPECT_EQ(value_, "Northwind");
}

TEST_F(TextFieldTest, StopsAtMaxLengthInCharacters) {
  props_.maxLength = 4;
  TypeIntoField("\xC3\xA9t\xC3\xA9 ensoleill\xC3\xA9");  // "été ensoleillé"
  EXPECT_EQ(value_, "\xC3\xA9t\xC3\xA9 ");
}

// A value given longer than the limit is shown whole, as an HTML input shows it: Backspace
// deletes one character, and typing adds none.
TEST_F(TextFieldTest, KeepsAValueOverMaxLengthToTheKeysPressed) {
  props_.maxLength = 4;
  value_ = "Northwind";
  harness_.Input().Frames(2);
  harness_.Input().Click(harness_.LastItem().Centre());
  harness_.Input().Press(ImGuiKey_End);
  harness_.Input().Press(ImGuiKey_Backspace);
  harness_.Input().Frames(1);
  EXPECT_EQ(value_, "Northwin");
  harness_.Input().Type("s");
  harness_.Input().Frames(1);
  EXPECT_EQ(value_, "Northwin");
}

TEST_F(TextFieldTest, IgnoresTypingWhenDisabled) {
  props_.disabled = true;
  TypeIntoField("Northwind");
  EXPECT_EQ(value_, "");
  EXPECT_EQ(changes_, 0);
}

TEST_F(TextFieldTest, TakesItsWidthAndTheHeightOfAMediumControl) {
  harness_.Input().Frames(1);
  EXPECT_EQ(Width(harness_.LastItem()), 280.0F);
  EXPECT_EQ(Height(harness_.LastItem()), CurrentTheme().metrics.ForSize(Size::Medium).height);
}

TEST_F(TextFieldTest, AddsALineForTheHelper) {
  harness_.Input().Frames(1);
  const float plain = Height(harness_.LastItem());
  props_.helper = "Shown on invoices.";
  harness_.Input().Frames(1);
  EXPECT_GT(Height(harness_.LastItem()), plain);
}

}  // namespace
}  // namespace demo::ui
