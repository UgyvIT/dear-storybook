#pragma once

#include <span>

#include "dsb/image/image.h"

namespace dsb::harness {

/// The geometry of a contact sheet, in pixels: a padded grid of equal cells, each a caption
/// line above an image box, under an optional title line.
struct SheetLayout {
  int columns = 0;
  int rows = 0;
  int cell_width = 0;  ///< The image box: the largest image, at least kMinCellWidth wide.
  int cell_height = 0;
  int caption_height = 0;  ///< The caption line plus the space under it.
  int title_height = 0;    ///< 0 without a title.
  int width = 0;           ///< The whole sheet.
  int height = 0;

  /// The image box of cell `index` (row-major).
  [[nodiscard]] Rect ImageBox(int index) const noexcept;
  /// The caption line of cell `index`.
  [[nodiscard]] Rect CaptionBox(int index) const noexcept;
};

inline constexpr int kSheetPadding = 16;
inline constexpr int kSheetColumnGap = 16;
inline constexpr int kSheetRowGap = 20;
inline constexpr int kCaptionGap = 6;
inline constexpr int kTitleGap = 12;
inline constexpr int kMinCellWidth = 96;
/// The image box of a sheet whose cells are all placeholders.
inline constexpr int kPlaceholderWidth = 160;
inline constexpr int kPlaceholderHeight = 90;

/// The layout of `sizes.size()` cells (the images' sizes; empty for placeholders) in `columns`
/// columns (0: the smallest count whose square holds every cell, which makes the grid at least
/// as wide as tall in cells), with
/// text lines `line_height` high. Sizes are not checked against kMaxImageExtent.
[[nodiscard]] SheetLayout LayOutSheet(std::span<const Rect> sizes, int columns, int line_height,
                                      bool has_title);

}  // namespace dsb::harness
