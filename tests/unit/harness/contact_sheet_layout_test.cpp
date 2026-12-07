#include "contact_sheet_layout.h"

#include <cstddef>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace dsb::harness {
namespace {

constexpr int kLine = 14;

std::vector<Rect> Sized(int count, int width, int height) {
  return std::vector<Rect>(static_cast<std::size_t>(count),
                           Rect{.x = 0, .y = 0, .width = width, .height = height});
}

TEST(LayOutSheet, PicksTheSquarestColumnCount) {
  for (const auto& [count, columns] :
       std::vector<std::pair<int, int>>{{1, 1}, {2, 2}, {3, 2}, {4, 2}, {5, 3}, {9, 3}, {10, 4}}) {
    EXPECT_EQ(LayOutSheet(Sized(count, 100, 50), 0, kLine, false).columns, columns) << count;
  }
}

TEST(LayOutSheet, NeverHasMoreColumnsThanCells) {
  const SheetLayout layout = LayOutSheet(Sized(3, 100, 50), 10, kLine, false);
  EXPECT_EQ(layout.columns, 3);
  EXPECT_EQ(layout.rows, 1);
}

TEST(LayOutSheet, MakesEveryCellAsLargeAsTheLargestImage) {
  const std::vector<Rect> sizes{{.width = 40, .height = 60}, {.width = 120, .height = 30}};
  const SheetLayout layout = LayOutSheet(sizes, 0, kLine, false);
  EXPECT_EQ(layout.cell_width, 120);
  EXPECT_EQ(layout.cell_height, 60);
}

TEST(LayOutSheet, KeepsCellsWideEnoughForACaption) {
  const SheetLayout layout = LayOutSheet(Sized(1, 10, 10), 0, kLine, false);
  EXPECT_EQ(layout.cell_width, kMinCellWidth);
  EXPECT_EQ(layout.cell_height, 10);
}

TEST(LayOutSheet, GivesASheetOfPlaceholdersADefaultBox) {
  const SheetLayout layout = LayOutSheet(Sized(2, 0, 0), 0, kLine, false);
  EXPECT_EQ(layout.cell_width, kPlaceholderWidth);
  EXPECT_EQ(layout.cell_height, kPlaceholderHeight);
}

TEST(LayOutSheet, ReservesALineForTheTitle) {
  EXPECT_EQ(LayOutSheet(Sized(1, 100, 50), 0, kLine, true).title_height, kLine + kTitleGap);
  EXPECT_EQ(LayOutSheet(Sized(1, 100, 50), 0, kLine, false).title_height, 0);
}

TEST(LayOutSheet, AddsUpTheSheetSize) {
  const SheetLayout layout = LayOutSheet(Sized(3, 100, 50), 2, kLine, false);
  EXPECT_EQ(layout.rows, 2);
  EXPECT_EQ(layout.caption_height, kLine + kCaptionGap);
  EXPECT_EQ(layout.width, (2 * kSheetPadding) + 200 + kSheetColumnGap);
  EXPECT_EQ(layout.height, (2 * kSheetPadding) + (2 * (layout.caption_height + 50)) + kSheetRowGap);
}

TEST(LayOutSheet, PlacesCellsRowByRow) {
  const SheetLayout layout = LayOutSheet(Sized(4, 100, 50), 2, kLine, true);
  const Rect caption = layout.CaptionBox(3);
  EXPECT_EQ(caption.x, kSheetPadding + 100 + kSheetColumnGap);
  EXPECT_EQ(caption.y,
            kSheetPadding + layout.title_height + layout.caption_height + 50 + kSheetRowGap);
  EXPECT_EQ(caption.height, kLine);
  const Rect image = layout.ImageBox(3);
  EXPECT_EQ(image.x, caption.x);
  EXPECT_EQ(image.y, caption.Bottom() + kCaptionGap);
  EXPECT_EQ(image.width, 100);
  EXPECT_EQ(image.height, 50);
}

}  // namespace
}  // namespace dsb::harness
