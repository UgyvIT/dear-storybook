#pragma once

#include <cstdint>
#include <string>
#include <variant>

namespace dsb::describe {

/// An RGBA colour with components in 0..1 (the layout of ImVec4).
struct Color4 {
  float r = 0.0F;
  float g = 0.0F;
  float b = 0.0F;
  float a = 1.0F;
  bool operator==(const Color4&) const = default;
};

/// A two-component vector (the layout of ImVec2).
struct Vec2 {
  float x = 0.0F;
  float y = 0.0F;
  bool operator==(const Vec2&) const = default;
};

/// The value of a scalar field in a type-independent form:
/// bool -> bool, signed integers and enums -> int64, unsigned -> uint64, floating -> double,
/// strings -> std::string, colours -> Color4, vectors -> Vec2. Containers hold monostate.
using FieldValue = std::variant<std::monostate, bool, std::int64_t, std::uint64_t, double,
                                std::string, Color4, Vec2>;

}  // namespace dsb::describe
