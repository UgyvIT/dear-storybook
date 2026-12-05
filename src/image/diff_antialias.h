#pragma once

#include "dsb/image/image.h"

namespace dsb::detail {

/// True if the pixel at (x, y) of `image` looks like anti-aliasing: among its eight neighbours
/// it has at most two of the same colour, both a darker and a brighter one, and the darkest or
/// the brightest of those sits inside a flat area (three or more equal neighbours) in both
/// `image` and `other`. That is the signature of an edge that exists in both images and was
/// merely smoothed differently. Both images must have the same size.
[[nodiscard]] bool IsAntialiased(const Image& image, int x, int y, const Image& other);

}  // namespace dsb::detail
