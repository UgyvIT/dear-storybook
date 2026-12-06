#pragma once

#include <cstdint>
#include <span>
#include <string>

#include "dsb/base/expected.h"
#include "dsb/image/image.h"

namespace dsb::harness {

/// One image of a contact sheet and the caption above it.
struct ContactSheetCell {
  /// Not owned; must outlive the call. Null or empty draws a "No image" placeholder, e.g. for a
  /// missing baseline.
  const Image* image = nullptr;
  std::string caption{};
};

struct ContactSheetOptions {
  int columns = 0;             ///< 0: as close to square as the cell count allows.
  std::string title{};         ///< A heading above the grid, when not empty.
  std::string theme = "dark";  ///< A DefaultHostAdapter theme: "dark" or "light".
};

/// The most pixels the images of one sheet can have together: every cell is at least as large
/// as its image, so images that cover more never fit in kMaxImageExtent. A caller that makes
/// the images one by one can stop once they do, instead of holding them all for a refusal.
inline constexpr std::uint64_t kMaxContactSheetPixels =
    std::uint64_t{kMaxImageExtent} * std::uint64_t{kMaxImageExtent};

/// Lays images out in a grid, each under its caption, and draws the sheet as one image: the
/// mode matrix, the baseline / actual / diff triptych of a failed snapshot and report
/// thumbnails are all contact sheets.
///
/// Images are copied at 1:1, pixel for pixel, inside a 1 px frame; transparent pixels show a
/// checkerboard. Every cell is as large as the largest image, captions longer than a cell are
/// cut with an ellipsis. Fails without cells, with negative columns, or when the sheet would
/// exceed kMaxImageExtent.
[[nodiscard]] Expected<Image> ComposeContactSheet(std::span<const ContactSheetCell> cells,
                                                  const ContactSheetOptions& options = {});

}  // namespace dsb::harness
