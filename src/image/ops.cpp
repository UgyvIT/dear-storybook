#include "dsb/image/ops.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace dsb {
namespace {

constexpr std::uint32_t kMaxChannel = 255;

std::uint8_t RoundedDivide(std::uint64_t sum, std::uint64_t count) {
  return static_cast<std::uint8_t>((sum + (count / 2)) / count);
}

// Averages the block [x0, x1) x [y0, y1), weighting colour by alpha.
Rgba8 AverageBlock(const Image& image, int x0, int y0, int x1, int y1) {
  std::uint64_t r = 0;
  std::uint64_t g = 0;
  std::uint64_t b = 0;
  std::uint64_t a = 0;
  std::uint64_t count = 0;
  for (int y = y0; y < y1; ++y) {
    for (int x = x0; x < x1; ++x) {
      const Rgba8 pixel = image.At(x, y);
      r += static_cast<std::uint64_t>(pixel.r) * pixel.a;
      g += static_cast<std::uint64_t>(pixel.g) * pixel.a;
      b += static_cast<std::uint64_t>(pixel.b) * pixel.a;
      a += pixel.a;
      ++count;
    }
  }
  if (a == 0) {
    return {};
  }
  return {RoundedDivide(r, a), RoundedDivide(g, a), RoundedDivide(b, a), RoundedDivide(a, count)};
}

}  // namespace

Image Crop(const Image& image, const Rect& rect) {
  const Rect area = Intersect(rect, image.Bounds());
  if (area.Empty()) {
    return {};
  }
  Image cropped(area.width, area.height);
  for (int y = 0; y < area.height; ++y) {
    const auto row = image.Pixels().subspan(
        (static_cast<std::size_t>(area.y + y) * static_cast<std::size_t>(image.Width()))
            + static_cast<std::size_t>(area.x),
        static_cast<std::size_t>(area.width));
    std::ranges::copy(row,
                      cropped.Pixels().begin() + (static_cast<std::ptrdiff_t>(y) * area.width));
  }
  return cropped;
}

Image DownscaleToFit(const Image& image, int max_side) {
  const int longest = std::max(image.Width(), image.Height());
  if (image.Empty() || max_side <= 0 || longest <= max_side) {
    return image;
  }
  const int factor = (longest + max_side - 1) / max_side;
  const int width = (image.Width() + factor - 1) / factor;
  const int height = (image.Height() + factor - 1) / factor;
  Image scaled(width, height);
  for (int y = 0; y < height; ++y) {
    for (int x = 0; x < width; ++x) {
      scaled.At(x, y) =
          AverageBlock(image, x * factor, y * factor, std::min((x + 1) * factor, image.Width()),
                       std::min((y + 1) * factor, image.Height()));
    }
  }
  return scaled;
}

void Blit(Image& target, const Image& source, int x, int y) {
  const Rect area = Intersect({x, y, source.Width(), source.Height()}, target.Bounds());
  for (int row = area.y; row < area.Bottom(); ++row) {
    for (int column = area.x; column < area.Right(); ++column) {
      target.At(column, row) = source.At(column - x, row - y);
    }
  }
}

void Fill(Image& image, const Rect& rect, Rgba8 colour) {
  const Rect area = Intersect(rect, image.Bounds());
  for (int y = area.y; y < area.Bottom(); ++y) {
    for (int x = area.x; x < area.Right(); ++x) {
      image.At(x, y) = colour;
    }
  }
}

void Unpremultiply(Image& image) {
  for (Rgba8& pixel : image.Pixels()) {
    if (pixel.a == 0) {
      pixel = {};
      continue;
    }
    const auto restore = [alpha = std::uint32_t{pixel.a}](std::uint8_t channel) {
      return static_cast<std::uint8_t>(
          std::min(kMaxChannel, ((channel * kMaxChannel) + (alpha / 2)) / alpha));
    };
    pixel = {restore(pixel.r), restore(pixel.g), restore(pixel.b), pixel.a};
  }
}

}  // namespace dsb
