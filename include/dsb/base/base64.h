#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"

namespace dsb::base64 {

/// Standard Base64 (RFC 4648, section 4) with '=' padding. Used for MCP image content.
[[nodiscard]] std::string Encode(std::span<const std::uint8_t> bytes);

/// Strict decoding: the input length must be a multiple of four, padding may only appear at the
/// end, and characters outside the standard alphabet (including whitespace) are errors.
[[nodiscard]] Expected<std::vector<std::uint8_t>> Decode(std::string_view text);

}  // namespace dsb::base64
