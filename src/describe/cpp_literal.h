#pragma once

#include <string>
#include <string_view>

#include "dsb/describe/field.h"

namespace dsb::describe::detail {

/// A C++ string literal: quotes, backslashes and control characters escaped; UTF-8 kept, and
/// bytes that are not UTF-8 written as octal escapes.
[[nodiscard]] std::string CppStringLiteral(std::string_view text);

/// A floating-point literal for a member of type `cpp_type` ("float" gets an f suffix,
/// "long double" an L), in the shortest form that round-trips: 140.0f, 0.42f, 1e-07f.
[[nodiscard]] std::string CppFloatLiteral(double value, std::string_view cpp_type);

/// The literal for the current value of a scalar field (not a group, optional or list).
[[nodiscard]] std::string CppScalarLiteral(const Field& field);

}  // namespace dsb::describe::detail
