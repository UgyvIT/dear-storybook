#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

#include "dsb/base/expected.h"
#include "dsb/image/image.h"

namespace dsb {

/// Encodes an image as an 8-bit RGBA PNG. The output depends only on the pixels (no timestamps,
/// fixed compression settings), so equal images give byte-equal files on every platform.
[[nodiscard]] Expected<std::vector<std::uint8_t>> EncodePng(const Image& image);

/// Decodes a PNG of any bit depth and colour type into RGBA8. Images wider or taller than
/// kMaxImageExtent are rejected.
[[nodiscard]] Expected<Image> DecodePng(std::span<const std::uint8_t> bytes);

/// Writes a PNG file atomically, creating missing parent directories.
[[nodiscard]] Expected<void> WritePngFile(const std::filesystem::path& path, const Image& image);

/// Reads and decodes a PNG file. A missing file is ErrorCode::kNotFound.
[[nodiscard]] Expected<Image> ReadPngFile(const std::filesystem::path& path);

}  // namespace dsb
