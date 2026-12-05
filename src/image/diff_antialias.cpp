#include "diff_antialias.h"

#include <algorithm>

#include "diff_yiq.h"

namespace dsb::detail {
namespace {

// More equal neighbours than this means the pixel is inside a flat area.
constexpr int kMaxEqualNeighbours = 2;

// The 3x3 neighbourhood of (x, y), clipped to the image. Pixels on the border start with one
// "equal neighbour" for the missing ones outside, as in pixelmatch.
struct Neighbourhood {
  Neighbourhood(const Image& image, int x, int y)
      : x0(std::max(x - 1, 0)),
        y0(std::max(y - 1, 0)),
        x1(std::min(x + 1, image.Width() - 1)),
        y1(std::min(y + 1, image.Height() - 1)),
        on_border(x == x0 || x == x1 || y == y0 || y == y1) {}

  int x0;
  int y0;
  int x1;
  int y1;
  bool on_border;
};

bool HasManyEqualNeighbours(const Image& image, int x, int y) {
  const Neighbourhood area(image, x, y);
  const Rgba8 centre = image.At(x, y);
  int equal = area.on_border ? 1 : 0;
  for (int nx = area.x0; nx <= area.x1; ++nx) {
    for (int ny = area.y0; ny <= area.y1; ++ny) {
      if ((nx != x || ny != y) && image.At(nx, ny) == centre) {
        ++equal;
        if (equal > kMaxEqualNeighbours) {
          return true;
        }
      }
    }
  }
  return false;
}

struct Extremes {
  double darkest = 0.0;    // most negative brightness of a neighbour relative to the centre
  double brightest = 0.0;  // most positive
  int darkest_x = 0;
  int darkest_y = 0;
  int brightest_x = 0;
  int brightest_y = 0;
  bool flat = false;  // too many equal neighbours to be anti-aliasing
};

// Scans the neighbours in pixelmatch's order (columns outer) so ties resolve identically: the
// first neighbour with the most extreme brightness wins.
Extremes FindExtremes(const Image& image, int x, int y) {
  const Neighbourhood area(image, x, y);
  const Rgba8 centre = image.At(x, y);
  Extremes found;
  int equal = area.on_border ? 1 : 0;
  for (int nx = area.x0; nx <= area.x1; ++nx) {
    for (int ny = area.y0; ny <= area.y1; ++ny) {
      if (nx == x && ny == y) {
        continue;
      }
      const double delta = BrightnessDelta(image.At(nx, ny), centre);
      if (delta == 0.0) {
        if (++equal > kMaxEqualNeighbours) {
          found.flat = true;
          return found;
        }
      } else if (delta < found.darkest) {
        found.darkest = delta;
        found.darkest_x = nx;
        found.darkest_y = ny;
      } else if (delta > found.brightest) {
        found.brightest = delta;
        found.brightest_x = nx;
        found.brightest_y = ny;
      }
    }
  }
  return found;
}

}  // namespace

bool IsAntialiased(const Image& image, int x, int y, const Image& other) {
  const Extremes extremes = FindExtremes(image, x, y);
  if (extremes.flat || extremes.darkest == 0.0 || extremes.brightest == 0.0) {
    return false;
  }
  const auto inside_flat_area = [&](int nx, int ny) {
    return HasManyEqualNeighbours(image, nx, ny) && HasManyEqualNeighbours(other, nx, ny);
  };
  return inside_flat_area(extremes.darkest_x, extremes.darkest_y)
         || inside_flat_area(extremes.brightest_x, extremes.brightest_y);
}

}  // namespace dsb::detail
