#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace dsb::sha256 {

/// A SHA-256 digest.
using Digest = std::array<std::uint8_t, 32>;

/// SHA-256 (FIPS 180-4) of `bytes`. Used for the digests MCP skill manifests carry, which
/// clients check the files they read against; not for anything secret.
[[nodiscard]] Digest Hash(std::span<const std::uint8_t> bytes) noexcept;

/// Hash() of the bytes of `text`.
[[nodiscard]] Digest Hash(std::string_view text) noexcept;

/// `digest` as 64 lowercase hexadecimal digits.
[[nodiscard]] std::string ToHex(const Digest& digest);

}  // namespace dsb::sha256
