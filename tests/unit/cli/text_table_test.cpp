#include "text_table.h"

#include <gtest/gtest.h>

namespace dsb::cli {
namespace {

TEST(TextTable, AlignsColumns) {
  TextTable table({"ID", "TITLE"});
  table.AddRow({"layout-card", "Layout/Card"});
  table.AddRow({"x", "Display/Status badge"});
  EXPECT_EQ(table.Render(),
            "ID           TITLE\n"
            "layout-card  Layout/Card\n"
            "x            Display/Status badge\n");
}

TEST(TextTable, CountsCodePointsNotBytes) {
  TextTable table({"NAME", "N"});
  table.AddRow({"Árvíz", "1"});
  table.AddRow({"Arviz", "2"});
  EXPECT_EQ(table.Render(),
            "NAME   N\n"
            "Árvíz  1\n"
            "Arviz  2\n");
}

TEST(TextTable, LeavesNoTrailingSpaces) {
  TextTable table({"ID", "PLAY"});
  table.AddRow({"a"});  // a missing cell is empty
  EXPECT_EQ(table.Render(), "ID  PLAY\na\n");
  EXPECT_EQ(table.RowCount(), 1U);
}

TEST(TextTable, DropsExtraCells) {
  TextTable table({"ID"});
  table.AddRow({"a", "b"});
  EXPECT_EQ(table.Render(), "ID\na\n");
}

}  // namespace
}  // namespace dsb::cli
