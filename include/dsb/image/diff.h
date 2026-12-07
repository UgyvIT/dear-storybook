#pragma once

#include "dsb/image/image.h"

namespace dsb {

/// How strictly Compare judges two images.
struct DiffOptions {
  /// Per-pixel colour distance that counts as different, 0 (any change) .. 1 (nothing). The
  /// distance is perceptual (YIQ), so 0.1 ignores changes the eye cannot tell apart.
  double threshold = 0.1;
  /// Pixels that look like anti-aliasing on an edge present in both images are reported but
  /// not counted as different.
  bool ignore_antialiasing = true;
  /// The comparison passes when at most max(max_diff_pixels, max_diff_ratio * pixels) pixels
  /// differ. Both default to zero: deterministic rendering should match exactly.
  double max_diff_ratio = 0.0;
  int max_diff_pixels = 0;

  bool operator==(const DiffOptions&) const = default;
};

/// What Compare found.
struct DiffResult {
  bool identical = false;      ///< Byte-equal: the fast path, no diff image.
  bool passed = false;         ///< Within the allowance and the same size.
  bool size_mismatch = false;  ///< Never passes; the non-overlapping area counts as different.
  int diff_pixels = 0;
  int antialiased_pixels = 0;  ///< Different, but judged to be anti-aliasing.
  int total_pixels = 0;        ///< Pixels of the larger extent of both images.
  double diff_ratio = 0.0;     ///< diff_pixels / total_pixels.
  Rect diff_bounds{};          ///< The smallest rectangle containing every differing pixel.
  /// The baseline faded to light grey, red where pixels differ, yellow where they are
  /// anti-aliasing. Empty when the images are identical.
  Image diff_image{};
};

/// How many of `total_pixels` pixels may differ for a comparison to pass: max(max_diff_pixels,
/// max_diff_ratio * total_pixels), rounded down, with the ratio taken in [0, 1] (NaN as 0) and
/// the count at 0 or more. A share meant to be whole, such as 0.29 of 100, allows that many,
/// although its product in doubles falls just short of it.
[[nodiscard]] long long AllowedDiffPixels(const DiffOptions& options, int total_pixels) noexcept;

/// Compares `actual` with `baseline` pixel by pixel. The colour metric and the anti-aliasing
/// detector follow pixelmatch (Mapbox, ISC licence): pixels are blended over white by alpha and
/// converted to YIQ, and their weighted distance is compared with 35215 * threshold^2, the
/// largest possible distance being 35215.
[[nodiscard]] DiffResult Compare(const Image& baseline, const Image& actual,
                                 const DiffOptions& options = {});

}  // namespace dsb
