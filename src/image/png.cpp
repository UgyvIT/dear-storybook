#include "dsb/image/png.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <limits>
#include <memory>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/error.h"
#include "dsb/base/file_io.h"

#include "stb_config.h"

// After stb_config.h, which declares them as stb_impl.cpp compiles them.
#include <stb_image.h>
#include <stb_image_write.h>

namespace dsb {
namespace {

constexpr int kChannels = 4;
constexpr std::array<std::uint8_t, 8> kPngSignature{0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};

struct StbFree {
  void operator()(stbi_uc* pixels) const noexcept { stbi_image_free(pixels); }
};

// The signature of stb's stbi_write_func; stb passes the chunk as non-const.
void AppendBytes(void* context, void* data, int size) {  // NOLINT(misc-const-correctness)
  auto* out = static_cast<std::vector<std::uint8_t>*>(context);
  const std::span bytes(static_cast<const std::uint8_t*>(data), static_cast<std::size_t>(size));
  out->insert(out->end(), bytes.begin(), bytes.end());
}

bool HasPngSignature(std::span<const std::uint8_t> bytes) {
  return bytes.size() >= kPngSignature.size()
         && std::ranges::equal(bytes.first(kPngSignature.size()), kPngSignature);
}

std::uint32_t ReadBigEndian32(std::span<const std::uint8_t, 4> bytes) {
  return (std::uint32_t{bytes[0]} << 24U) | (std::uint32_t{bytes[1]} << 16U)
         | (std::uint32_t{bytes[2]} << 8U) | std::uint32_t{bytes[3]};
}

// The bytes stb inflates the image data into, as it sizes them: per row, each channel's samples
// and a filter byte. Zero for a colour type PNG does not have, which stb reports itself.
std::uint64_t InflatedBytes(std::uint32_t width, std::uint32_t height, std::uint8_t bit_depth,
                            std::uint8_t colour_type) {
  constexpr std::array<std::uint8_t, 7> kChannelsOfType{1, 0, 3, 1, 2, 0, 4};
  if (colour_type >= kChannelsOfType.size()) {
    return 0;
  }
  const std::uint64_t row_bytes_per_channel = ((std::uint64_t{width} * bit_depth) + 7) / 8;
  return (row_bytes_per_channel * height * kChannelsOfType.at(colour_type)) + height;
}

// Rejects oversized images from the IHDR chunk, before anything is allocated. Every PNG starts
// with signature, IHDR length, "IHDR", width, height, bit depth, colour type.
Expected<void> CheckDeclaredSize(std::span<const std::uint8_t> bytes) {
  constexpr std::size_t kTypeOffset = 12;
  constexpr std::string_view kHeaderType = "IHDR";
  constexpr std::size_t kWidthOffset = 16;
  constexpr std::size_t kHeightOffset = 20;
  constexpr std::size_t kBitDepthOffset = 24;
  constexpr std::size_t kColourTypeOffset = 25;
  if (bytes.size() <= kColourTypeOffset) {
    return MakeError(ErrorCode::kParse, "Truncated PNG: the image header is incomplete");
  }
  // Apple's CgBI variant puts a chunk of its own first, and stb would read it as RGB.
  if (!std::ranges::equal(bytes.subspan(kTypeOffset, kHeaderType.size()), kHeaderType)) {
    return MakeError(ErrorCode::kParse,
                     "Not a standard PNG: its first chunk is not the image header");
  }
  const std::uint32_t width = ReadBigEndian32(bytes.subspan(kWidthOffset).first<4>());
  const std::uint32_t height = ReadBigEndian32(bytes.subspan(kHeightOffset).first<4>());
  constexpr auto kLimit = static_cast<std::uint32_t>(kMaxImageExtent);
  if (width > kLimit || height > kLimit) {
    return MakeError(ErrorCode::kUnsupported,
                     std::format("PNG of {}x{} pixels exceeds the limit of {} pixels per side",
                                 width, height, kMaxImageExtent));
  }
  // stb sizes that buffer with an int: past it, the allocation fails without a reason.
  const std::uint8_t bit_depth = bytes[kBitDepthOffset];
  if (InflatedBytes(width, height, bit_depth, bytes[kColourTypeOffset])
      > static_cast<std::uint64_t>(std::numeric_limits<int>::max())) {
    return MakeError(ErrorCode::kUnsupported,
                     std::format("PNG of {}x{} pixels at {} bits per channel holds more than "
                                 "2 GiB of image data",
                                 width, height, bit_depth));
  }
  return {};
}

Unexpected<Error> WithPath(Error error, const std::filesystem::path& path) {
  error.context = path.generic_string();
  return Unexpected(std::move(error));
}

}  // namespace

Expected<std::vector<std::uint8_t>> EncodePng(const Image& image) {
  if (image.Empty()) {
    return MakeError(ErrorCode::kInvalidArgument, "Cannot encode an empty image as PNG");
  }
  std::vector<std::uint8_t> png;
  const int ok = stbi_write_png_to_func(&AppendBytes, &png, image.Width(), image.Height(),
                                        kChannels, image.Bytes().data(),
                                        static_cast<std::ptrdiff_t>(image.Width()) * kChannels);
  if (ok == 0) {
    return MakeError(ErrorCode::kInternal, std::format("PNG encoding of a {}x{} image failed",
                                                       image.Width(), image.Height()));
  }
  return png;
}

Expected<Image> DecodePng(std::span<const std::uint8_t> bytes) {
  if (!HasPngSignature(bytes)) {
    return MakeError(ErrorCode::kParse, "Not a PNG file (the PNG signature is missing)");
  }
  if (auto checked = CheckDeclaredSize(bytes); !checked) {
    return Unexpected(std::move(checked).error());
  }
  if (bytes.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
    return MakeError(ErrorCode::kUnsupported, "PNG data larger than 2 GiB is not supported");
  }
  int width = 0;
  int height = 0;
  int channels_in_file = 0;
  ClearStbFailureReason();  // a failure that sets none must not show an earlier one
  const std::unique_ptr<stbi_uc, StbFree> pixels(stbi_load_from_memory(
      bytes.data(), static_cast<int>(bytes.size()), &width, &height, &channels_in_file, kChannels));
  if (!pixels) {
    const char* reason = stbi_failure_reason();  // null when an allocation failed
    return MakeError(ErrorCode::kParse, std::format("Corrupt or unsupported PNG data ({})",
                                                    reason != nullptr ? reason : "out of memory"));
  }
  Image image(width, height);
  std::copy_n(pixels.get(), image.Bytes().size(), image.Bytes().begin());
  return image;
}

Expected<void> WritePngFile(const std::filesystem::path& path, const Image& image) {
  Expected<std::vector<std::uint8_t>> png = EncodePng(image);
  if (!png) {
    return WithPath(std::move(png).error(), path);
  }
  return WriteFileAtomic(path, *png);
}

Expected<Image> ReadPngFile(const std::filesystem::path& path) {
  Expected<std::vector<std::uint8_t>> bytes = ReadBinaryFile(path);
  if (!bytes) {
    return Unexpected(std::move(bytes).error());
  }
  Expected<Image> image = DecodePng(*bytes);
  if (!image) {
    return WithPath(std::move(image).error(), path);
  }
  return image;
}

}  // namespace dsb
