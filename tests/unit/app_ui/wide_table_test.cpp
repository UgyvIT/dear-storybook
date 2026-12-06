#include "widgets/wide_table.h"

#include <vector>

#include <gtest/gtest.h>

namespace dsb::app_ui {
namespace {

TEST(PlanColumns, SharesTheRoomByWeightWhenEveryColumnGetsItsLeast) {
  const std::vector<TableColumn> columns = {{.weight = 1.0F, .least = 40.0F, .wish = 60.0F},
                                            {.weight = 3.0F, .least = 100.0F, .wish = 300.0F}};
  const ColumnPlan plan = PlanColumns(columns, 400.0F);  // 100 and 300
  EXPECT_EQ(plan.fit, TableFit::kWeights);
  EXPECT_EQ(plan.widths, (std::vector<float>{1.0F, 3.0F}));
}

TEST(PlanColumns, GivesEachColumnItsLeastAndTheRestByWhatItWishesFor) {
  // By weight, the first would get 100 of the 200 it needs.
  const std::vector<TableColumn> columns = {{.weight = 1.0F, .least = 200.0F, .wish = 200.0F},
                                            {.weight = 1.0F, .least = 40.0F, .wish = 140.0F},
                                            {.weight = 1.0F, .least = 10.0F, .wish = 110.0F}};
  const ColumnPlan plan = PlanColumns(columns, 300.0F);  // 50 past the leasts, 200 wished for
  EXPECT_EQ(plan.fit, TableFit::kContent);
  EXPECT_EQ(plan.widths, (std::vector<float>{200.0F, 65.0F, 35.0F}));
}

TEST(PlanColumns, GivesEveryWishWhenTheyAllFit) {
  const std::vector<TableColumn> columns = {{.weight = 1.0F, .least = 150.0F, .wish = 150.0F},
                                            {.weight = 1.0F, .least = 20.0F, .wish = 50.0F}};
  const ColumnPlan plan = PlanColumns(columns, 260.0F);
  EXPECT_EQ(plan.fit, TableFit::kContent);
  EXPECT_EQ(plan.widths, (std::vector<float>{150.0F, 50.0F}));  // stretched to the room
}

TEST(PlanColumns, ScrollsAtTheWishesWhenTheLeastsDoNotFit) {
  const std::vector<TableColumn> columns = {{.weight = 1.0F, .least = 120.0F, .wish = 180.0F},
                                            {.weight = 1.0F, .least = 90.0F, .wish = 60.0F}};
  const ColumnPlan plan = PlanColumns(columns, 200.0F);
  EXPECT_EQ(plan.fit, TableFit::kScroll);
  EXPECT_EQ(plan.widths, (std::vector<float>{180.0F, 90.0F})) << "never below the least";
}

TEST(PlanColumns, ScrollsWhenThereIsNoRoomAtAll) {
  const std::vector<TableColumn> columns = {{.weight = 1.0F, .least = 10.0F, .wish = 20.0F}};
  EXPECT_EQ(PlanColumns(columns, -5.0F).fit, TableFit::kScroll);
}

}  // namespace
}  // namespace dsb::app_ui
