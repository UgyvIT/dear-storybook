#include <array>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "component_harness.h"
#include "demo/ui/DataTable.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

using testing::ComponentHarness;

TEST(DataTableNaturalOrder, ComparesNumbersByValue) {
  EXPECT_TRUE(NaturalLess("$980", "$1,240"));
  EXPECT_FALSE(NaturalLess("$1,240", "$980"));
  EXPECT_TRUE(NaturalLess("item 9", "item 10"));
  EXPECT_TRUE(NaturalLess("007", "8"));
}

// Longer than any integer type, and past where a std::string would still keep them in place.
TEST(DataTableNaturalOrder, ComparesLongRunsOfDigitsDigitByDigit) {
  EXPECT_TRUE(NaturalLess("12345678901234567890", "12,345,678,901,234,567,891"));
  EXPECT_FALSE(NaturalLess("1,000,000,000,000,000,000", "999,999,999,999,999,999"));
  EXPECT_FALSE(NaturalLess("000012345678901234567890", "12345678901234567890"));
  EXPECT_FALSE(NaturalLess("12345678901234567890", "000012345678901234567890"));
  EXPECT_TRUE(NaturalLess("0", "00001"));
}

// A comma separates thousands only before a group of three digits: "1,5" is not 15, nor "3,10"
// 310.
TEST(DataTableNaturalOrder, TakesACommaForAThousandsSeparatorOnlyBeforeThreeDigits) {
  EXPECT_TRUE(NaturalLess("1,5", "4"));
  EXPECT_TRUE(NaturalLess("3,10", "12"));
  EXPECT_TRUE(NaturalLess("1,2345", "99"));
  EXPECT_TRUE(NaturalLess("999", "1,000"));
}

TEST(DataTableNaturalOrder, IgnoresCaseAndPutsPrefixesFirst) {
  EXPECT_TRUE(NaturalLess("alpine", "Contoso"));
  EXPECT_TRUE(NaturalLess("Team", "Teams"));
  EXPECT_FALSE(NaturalLess("Team", "team"));
  EXPECT_FALSE(NaturalLess("team", "Team"));
}

// Bytes compare as unsigned, as std::string does: a letter beyond ASCII sorts after 'z' on
// every platform, not before the digits where char is signed and after them where it is not.
TEST(DataTableNaturalOrder, PutsLettersBeyondAsciiAfterTheAsciiOnes) {
  EXPECT_TRUE(NaturalLess("zebra", "\xC3\x89mile"));  // "Émile"
  EXPECT_FALSE(NaturalLess("\xC3\x89mile", "zebra"));
  EXPECT_TRUE(NaturalLess("42", "\xC3\x89mile"));
}

constexpr std::array<std::string_view, 2> kFirst{"Contoso Labs", "$980"};
constexpr std::array<std::string_view, 2> kSecond{"Alpine Toys", "$1,240"};
constexpr std::array<DataRow, 2> kRows{{{.cells = kFirst}, {.cells = kSecond}}};
constexpr std::array<Column, 2> kColumns{
    {{.title = "Customer", .sortable = true}, {.title = "MRR", .width = 90.0F, .sortable = true}}};

class DataTableTest : public ::testing::Test {
 protected:
  DataTableTest() : harness_([this] { Draw(); }) {
    props_.columns = kColumns;
    props_.rows = kRows;
  }

  // The table's sort is controlled: written back here, as a caller does.
  void Draw() {
    origin_ = ImGui::GetCursorScreenPos();
    const DataTableResult result = DataTable("##table", props_);
    if (result.sortChanged) {
      props_.sortColumn = result.sortColumn;
      props_.sortAscending = result.sortAscending;
    }
    if (result.clickedRow >= 0) {
      clicked_ = result.clickedRow;
    }
    hovered_ = result.hoveredRow;
    selected_ = result.selectedCount;
  }

  // A point in the row shown at `row` (0 is the header), `x` pixels into the table.
  [[nodiscard]] ImVec2 RowPoint(int row, float x = 40.0F) const {
    const float height = CurrentTheme().metrics.ForSize(Size::Medium).height;
    return {origin_.x + x, origin_.y + (height * (static_cast<float>(row) + 0.5F))};
  }

  // Clicks the box in the header that selects every row.
  void ClickSelectAll() {
    const Metrics& m = CurrentTheme().metrics;
    harness_.Input().Click(RowPoint(0, m.spacing + (m.toggle.box * 0.5F)));
  }

  DataTableProps props_;
  ImVec2 origin_{};
  int clicked_ = -1;
  int hovered_ = -1;
  int selected_ = 0;
  ComponentHarness harness_;
};

TEST_F(DataTableTest, ReportsAClickedRowByItsIndexInTheRows) {
  props_.sortColumn = 0;  // "Alpine Toys", the second row, comes first
  harness_.Input().Frames(2);
  harness_.Input().Click(RowPoint(1));
  EXPECT_EQ(clicked_, 1);
}

TEST_F(DataTableTest, SortsByAClickedHeaderAscendingFirstThenFlips) {
  harness_.Input().Frames(2);
  harness_.Input().Click(RowPoint(0));
  EXPECT_EQ(props_.sortColumn, 0);
  EXPECT_TRUE(props_.sortAscending);
  harness_.Input().Click(RowPoint(0));
  EXPECT_FALSE(props_.sortAscending);
}

// The checkbox lies on its row: the pointer on it is on the row still.
TEST_F(DataTableTest, ReportsTheRowHoveredOnItsCheckbox) {
  props_.selectable = true;
  harness_.Input().Frames(2);
  const Metrics& m = CurrentTheme().metrics;
  harness_.Input().MoveMouse(RowPoint(1, 100.0F));
  harness_.Input().Frames(2);
  ASSERT_EQ(hovered_, 0);
  harness_.Input().MoveMouse(RowPoint(1, m.spacing + (m.toggle.box * 0.5F)));
  harness_.Input().Frames(2);
  EXPECT_EQ(hovered_, 0);
}

TEST_F(DataTableTest, SelectsEveryRowFromTheHeader) {
  props_.selectable = true;
  harness_.Input().Frames(2);
  ClickSelectAll();
  EXPECT_EQ(selected_, 2);
}

// Skeleton rows or an error stand in for the rows: the header's box would select rows unseen.
TEST_F(DataTableTest, SelectsNoRowsWhileLoading) {
  props_.selectable = true;
  props_.loading = true;
  harness_.Input().Frames(2);
  ClickSelectAll();
  EXPECT_EQ(selected_, 0);
}

TEST_F(DataTableTest, SelectsNoRowsBehindAnError) {
  props_.selectable = true;
  props_.error = "The service is down.";
  harness_.Input().Frames(2);
  ClickSelectAll();
  EXPECT_EQ(selected_, 0);
}

TEST_F(DataTableTest, ShowsTheEmptyTextUnderTheHeader) {
  props_.rows = {};
  harness_.Input().Frames(1);
  // The last item is the empty state below the header, not the table itself.
  const float header = CurrentTheme().metrics.ForSize(Size::Medium).height;
  EXPECT_GE(harness_.LastItem().min.y, origin_.y + header);
}

}  // namespace
}  // namespace demo::ui
