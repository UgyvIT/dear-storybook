#include "contact_sheet_layout.h"

#include <algorithm>
#include <span>

namespace dsb::harness {
namespace {

int SquarestColumns(int count) {
  int columns = 1;
  while (columns * columns < count) {
    ++columns;
  }
  return columns;
}

}  // namespace

Rect SheetLayout::ImageBox(int index) const noexcept {
  const Rect caption = CaptionBox(index);
  return {.x = caption.x,
          .y = caption.Bottom() + kCaptionGap,
          .width = cell_width,
          .height = cell_height};
}

Rect SheetLayout::CaptionBox(int index) const noexcept {
  const int column = index % columns;
  const int row = index / columns;
  return {.x = kSheetPadding + (column * (cell_width + kSheetColumnGap)),
          .y = kSheetPadding + title_height + (row * (caption_height + cell_height + kSheetRowGap)),
          .width = cell_width,
          .height = caption_height - kCaptionGap};
}

SheetLayout LayOutSheet(std::span<const Rect> sizes, int columns, int line_height, bool has_title) {
  const auto count = static_cast<int>(sizes.size());
  SheetLayout layout;
  layout.columns =
      std::clamp(columns > 0 ? columns : SquarestColumns(count), 1, std::max(count, 1));
  layout.rows = (count + layout.columns - 1) / layout.columns;
  for (const Rect& size : sizes) {
    layout.cell_width = std::max(layout.cell_width, size.width);
    layout.cell_height = std::max(layout.cell_height, size.height);
  }
  if (layout.cell_width == 0 || layout.cell_height == 0) {
    layout.cell_width = kPlaceholderWidth;
    layout.cell_height = kPlaceholderHeight;
  }
  layout.cell_width = std::max(layout.cell_width, kMinCellWidth);
  layout.caption_height = line_height + kCaptionGap;
  layout.title_height = has_title ? line_height + kTitleGap : 0;
  layout.width = (2 * kSheetPadding) + (layout.columns * layout.cell_width)
                 + ((layout.columns - 1) * kSheetColumnGap);
  layout.height = (2 * kSheetPadding) + layout.title_height
                  + (layout.rows * (layout.caption_height + layout.cell_height))
                  + ((layout.rows - 1) * kSheetRowGap);
  return layout;
}

}  // namespace dsb::harness
