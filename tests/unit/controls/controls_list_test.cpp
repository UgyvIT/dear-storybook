#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>

#include "controls_harness.h"

namespace dsb::controls {
namespace {

using testing::ControlsHarness;

struct ListProps {
  std::vector<std::string> rows{"A-1", "B-2"};
};

template <class V>
void Describe(ListProps& p, V& v) {
  v.field("rows", p.rows);
}

// Tab order: the header, its add button, then per element: handle, text, remove.
constexpr int kHeader = 1;
constexpr int kAdd = 2;
constexpr int kFirstHandle = 3;
constexpr int kFirstRemove = 5;
constexpr int kStopsPerElement = 3;

class ListControlsTest : public ::testing::Test {
 protected:
  void SetUp() override { panel_.Input().Frames(2); }

  [[nodiscard]] const std::vector<std::string>& Rows() { return panel_.Value().rows; }

  ControlsHarness<ListProps> panel_;
};

TEST_F(ListControlsTest, AddsAnElementWithTheDefaultValue) {
  panel_.Input().Tab(kAdd);
  panel_.Input().Press(ImGuiKey_Space);
  EXPECT_EQ(Rows(), (std::vector<std::string>{"A-1", "B-2", ""}));
  EXPECT_EQ(panel_.StructuralEdits(), 1);
}

// A structural edit sends the whole args back, the read-only ones too: the harness, like the
// workbench, must take them, or the edit is lost.
struct VersionedListProps {
  std::vector<std::string> rows{"A-1"};
  std::string_view version = "1.0";
};

template <class V>
void Describe(VersionedListProps& p, V& v) {
  v.field("rows", p.rows);
  v.field("version", p.version).readonly();
}

TEST(ListControls, AddsAnElementNextToAReadOnlyField) {
  ControlsHarness<VersionedListProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab(kAdd);
  panel.Input().Press(ImGuiKey_Space);
  EXPECT_EQ(panel.Value().rows, (std::vector<std::string>{"A-1", ""}));
  EXPECT_EQ(panel.Value().version, "1.0");
  EXPECT_EQ(panel.StructuralEdits(), 1);
}

struct NotesProps {
  std::vector<std::string> notes{"first", "second"};
};

template <class V>
void Describe(NotesProps& p, V& v) {
  v.field("notes", p.notes).multiline();
}

// A multiline text box is a child window: as wide as the row, it would take the clicks meant
// for the remove button beside it.
TEST(ListControls, RemovesAMultilineElementWithAClick) {
  ControlsHarness<NotesProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab(kFirstRemove);
  const ImVec2 remove = panel.Input().FocusedRect().Centre();
  panel.Input().Press(ImGuiKey_Escape);
  panel.Input().Click(remove);
  EXPECT_EQ(panel.Value().notes, (std::vector<std::string>{"second"}));
}

TEST_F(ListControlsTest, RemovesAnElement) {
  panel_.Input().Tab(kFirstRemove);
  panel_.Input().Press(ImGuiKey_Space);
  EXPECT_EQ(Rows(), (std::vector<std::string>{"B-2"}));
}

TEST_F(ListControlsTest, MovesAnElementWithTheKeyboard) {
  panel_.Input().Tab(kFirstHandle);
  panel_.Input().Press(dsb::testing::WithCtrl(ImGuiKey_DownArrow));
  EXPECT_EQ(Rows(), (std::vector<std::string>{"B-2", "A-1"}));
}

struct ThreeRows {
  std::vector<std::string> rows{"A", "B", "C"};
};

template <class V>
void Describe(ThreeRows& p, V& v) {
  v.field("rows", p.rows);
}

// The keyboard stays on the element it moved, so the next press moves it on.
TEST(ListControls, KeepsMovingTheSameElementWithTheKeyboard) {
  ControlsHarness<ThreeRows> panel;
  panel.Input().Frames(2);
  panel.Input().Tab(kFirstHandle);
  panel.Input().Press(dsb::testing::WithCtrl(ImGuiKey_DownArrow));
  panel.Input().Press(dsb::testing::WithCtrl(ImGuiKey_DownArrow));
  EXPECT_EQ(panel.Value().rows, (std::vector<std::string>{"B", "C", "A"}));
  panel.Input().Press(dsb::testing::WithCtrl(ImGuiKey_UpArrow));
  EXPECT_EQ(panel.Value().rows, (std::vector<std::string>{"B", "A", "C"}));
}

struct Item {
  std::string name;
  int size = 0;
};

template <class V>
void Describe(Item& p, V& v) {
  v.field("name", p.name);
  v.field("size", p.size);
}

struct ThreeItems {
  std::vector<Item> items{{.name = "A"}, {.name = "B"}, {.name = "C"}};
};

template <class V>
void Describe(ThreeItems& p, V& v) {
  v.field("items", p.items);
}

std::string Names(const ThreeItems& props) {
  std::string names;
  for (const Item& item : props.items) {
    names += item.name;
  }
  return names;
}

// Below the handle of a struct are its members, not the next handle, which arrow navigation
// would reach: the keyboard follows the element itself.
TEST(ListControls, KeepsMovingTheSameStructWithTheKeyboard) {
  ControlsHarness<ThreeItems> panel;
  panel.Input().Frames(2);
  panel.Input().Tab(kFirstHandle);
  panel.Input().Press(dsb::testing::WithCtrl(ImGuiKey_DownArrow));
  panel.Input().Press(dsb::testing::WithCtrl(ImGuiKey_DownArrow));
  EXPECT_EQ(Names(panel.Value()), "BCA");
  panel.Input().Press(dsb::testing::WithCtrl(ImGuiKey_UpArrow));
  EXPECT_EQ(Names(panel.Value()), "BAC");
}

TEST_F(ListControlsTest, MovesAnElementByDraggingItsHandle) {
  panel_.Input().Tab(kFirstHandle);
  const ImVec2 first = panel_.Input().FocusedRect().Centre();
  panel_.Input().Tab(kStopsPerElement);
  const ImVec2 second = panel_.Input().FocusedRect().Centre();
  panel_.Input().Press(ImGuiKey_Escape);
  panel_.Input().Drag(first, second);
  EXPECT_EQ(Rows(), (std::vector<std::string>{"B-2", "A-1"}));
}

TEST_F(ListControlsTest, EditsAnElementInPlace) {
  panel_.Input().Tab(kFirstHandle + 1);
  panel_.Input().Press(dsb::testing::WithCtrl(ImGuiKey_A));
  panel_.Input().Type("C-3");
  EXPECT_EQ(Rows(), (std::vector<std::string>{"C-3", "B-2"}));
  EXPECT_EQ(panel_.StructuralEdits(), 0);  // a value edit, not a structural one
}

TEST_F(ListControlsTest, CollapsesTheList) {
  const float open = panel_.ContentHeight();
  panel_.Input().Tab(kHeader);
  panel_.Input().Press(ImGuiKey_LeftArrow);
  EXPECT_LT(panel_.ContentHeight(), open);
}

struct LongLabelProps {
  std::vector<std::string> rows{"A-1", "B-2"};
};

template <class V>
void Describe(LongLabelProps& p, V& v) {
  v.field("rows_of_the_quarterly_report", p.rows);
}

// A header as wide as its label would reach under the reset button and take its clicks: ImGui
// gives a click to the item drawn first.
TEST(ListControls, ResetsAListWithALongLabelWithAClick) {
  ControlsHarness<LongLabelProps> panel;
  panel.Input().Frames(2);
  panel.Input().Tab(kFirstRemove);
  panel.Input().Press(ImGuiKey_Space);
  ASSERT_EQ(panel.Value().rows.size(), 1U);
  panel.Input().Tab(3);  // "Reset all", the header, then its reset button
  const ImVec2 reset = panel.Input().FocusedRect().Centre();
  panel.Input().Press(ImGuiKey_Escape);
  panel.Input().Click(reset);
  EXPECT_EQ(panel.Value().rows, (std::vector<std::string>{"A-1", "B-2"}));
}

TEST_F(ListControlsTest, ResetsTheWholeListToItsDefault) {
  panel_.Input().Tab(kFirstRemove);
  panel_.Input().Press(ImGuiKey_Space);
  ASSERT_EQ(Rows().size(), 1U);
  // On from the remove button: "Reset all" (enabled now), the header, then its reset button.
  panel_.Input().Tab(3);
  panel_.Input().Press(ImGuiKey_Space);
  EXPECT_EQ(Rows(), (std::vector<std::string>{"A-1", "B-2"}));
}

}  // namespace
}  // namespace dsb::controls
