#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace dsb {

/// An 8-bit RGBA pixel with straight (non-premultiplied) alpha.
struct Rgba8 {
  std::uint8_t r = 0;
  std::uint8_t g = 0;
  std::uint8_t b = 0;
  std::uint8_t a = 0;
  bool operator==(const Rgba8&) const = default;
};
static_assert(sizeof(Rgba8) == 4, "Rgba8 must match the RGBA8 byte layout");

/// An axis-aligned rectangle in pixels; x and y are the top-left corner.
struct Rect {
  int x = 0;
  int y = 0;
  int width = 0;
  int height = 0;

  [[nodiscard]] bool Empty() const noexcept { return width <= 0 || height <= 0; }
  [[nodiscard]] int Right() const noexcept { return x + width; }
  [[nodiscard]] int Bottom() const noexcept { return y + height; }
  [[nodiscard]] bool Contains(int px, int py) const noexcept {
    return px >= x && py >= y && px < Right() && py < Bottom();
  }
  bool operator==(const Rect&) const = default;
};

/// The overlap of two rectangles (empty if they do not overlap).
[[nodiscard]] Rect Intersect(const Rect& a, const Rect& b) noexcept;

/// The smallest rectangle containing both; an empty rectangle contributes nothing.
[[nodiscard]] Rect Union(const Rect& a, const Rect& b) noexcept;

/// The largest width or height an Image may have.
inline constexpr int kMaxImageExtent = 16384;

/// An RGBA8 image, row-major, top row first, straight alpha.
class Image {
 public:
  Image() = default;
  /// An image filled with `fill`. Sizes outside [0, kMaxImageExtent] give an empty image.
  Image(int width, int height, Rgba8 fill = {});

  [[nodiscard]] int Width() const noexcept { return width_; }
  [[nodiscard]] int Height() const noexcept { return height_; }
  [[nodiscard]] bool Empty() const noexcept { return pixels_.empty(); }
  [[nodiscard]] Rect Bounds() const noexcept { return {0, 0, width_, height_}; }

  /// The pixel at (x, y); requires Bounds().Contains(x, y).
  [[nodiscard]] Rgba8& At(int x, int y) noexcept;
  [[nodiscard]] const Rgba8& At(int x, int y) const noexcept;

  [[nodiscard]] std::span<Rgba8> Pixels() noexcept { return pixels_; }
  [[nodiscard]] std::span<const Rgba8> Pixels() const noexcept { return pixels_; }
  /// The pixels as R, G, B, A bytes, Width() * 4 bytes per row.
  [[nodiscard]] std::span<std::uint8_t> Bytes() noexcept;
  [[nodiscard]] std::span<const std::uint8_t> Bytes() const noexcept;

  bool operator==(const Image&) const = default;

 private:
  int width_ = 0;
  int height_ = 0;
  std::vector<Rgba8> pixels_;
};

}  // namespace dsb
