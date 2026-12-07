#include "dsb/image/image.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

namespace dsb {
namespace {

bool ValidExtent(int extent) noexcept {
  return extent >= 0 && extent <= kMaxImageExtent;
}

std::size_t Index(int x, int y, int width) noexcept {
  return (static_cast<std::size_t>(y) * static_cast<std::size_t>(width))
         + static_cast<std::size_t>(x);
}

}  // namespace

Rect Intersect(const Rect& a, const Rect& b) noexcept {
  const int left = std::max(a.x, b.x);
  const int top = std::max(a.y, b.y);
  const int right = std::min(a.Right(), b.Right());
  const int bottom = std::min(a.Bottom(), b.Bottom());
  if (right <= left || bottom <= top) {
    return {};
  }
  return {left, top, right - left, bottom - top};
}

Rect Union(const Rect& a, const Rect& b) noexcept {
  if (a.Empty()) {
    return b.Empty() ? Rect{} : b;
  }
  if (b.Empty()) {
    return a;
  }
  const int left = std::min(a.x, b.x);
  const int top = std::min(a.y, b.y);
  return {left, top, std::max(a.Right(), b.Right()) - left, std::max(a.Bottom(), b.Bottom()) - top};
}

Image::Image(int width, int height, Rgba8 fill) {
  if (!ValidExtent(width) || !ValidExtent(height) || width == 0 || height == 0) {
    return;
  }
  width_ = width;
  height_ = height;
  pixels_.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height), fill);
}

Rgba8& Image::At(int x, int y) noexcept {
  return pixels_[Index(x, y, width_)];
}

const Rgba8& Image::At(int x, int y) const noexcept {
  return pixels_[Index(x, y, width_)];
}

std::span<std::uint8_t> Image::Bytes() noexcept {
  return {reinterpret_cast<std::uint8_t*>(pixels_.data()), pixels_.size() * sizeof(Rgba8)};
}

std::span<const std::uint8_t> Image::Bytes() const noexcept {
  return {reinterpret_cast<const std::uint8_t*>(pixels_.data()), pixels_.size() * sizeof(Rgba8)};
}

}  // namespace dsb
