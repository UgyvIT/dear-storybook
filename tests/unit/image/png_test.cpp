#include "dsb/image/png.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"
#include "dsb/image/image.h"

#include "support/expected_access.h"
#include "support/temp_dir.h"

namespace dsb {
namespace {

using dsb::testing::ValueOf;

// Tiny PNGs written by hand (Python zlib + struct), so decoding is tested against files stb did
// not produce itself.
constexpr std::array<std::uint8_t, 68> kGray8{
    0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48,
    0x44, 0x52, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x01, 0x08, 0x00, 0x00, 0x00,
    0x00, 0xD1, 0x49, 0x20, 0x56, 0x00, 0x00, 0x00, 0x0B, 0x49, 0x44, 0x41, 0x54, 0x78,
    0xDA, 0x63, 0x60, 0xF8, 0x0F, 0x00, 0x01, 0x02, 0x01, 0x00, 0xD1, 0x1A, 0xCB, 0x8F,
    0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82};  // 2x1: 0, 255
constexpr std::array<std::uint8_t, 68> kGrayAlpha8{
    0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48,
    0x44, 0x52, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x08, 0x04, 0x00, 0x00,
    0x00, 0xB5, 0x1C, 0x0C, 0x02, 0x00, 0x00, 0x00, 0x0B, 0x49, 0x44, 0x41, 0x54, 0x78,
    0xDA, 0x63, 0x38, 0x91, 0x02, 0x00, 0x01, 0xF7, 0x01, 0x2D, 0x03, 0xB9, 0xD4, 0x5A,
    0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82};  // 1x1: 200, a 100
constexpr std::array<std::uint8_t, 72> kRgb16{
    0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44,
    0x52, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x10, 0x02, 0x00, 0x00, 0x00, 0xC0,
    0xE7, 0x8F, 0x9D, 0x00, 0x00, 0x00, 0x0F, 0x49, 0x44, 0x41, 0x54, 0x78, 0xDA, 0x63, 0xF8,
    0xFF, 0xBF, 0xA1, 0x81, 0x81, 0x01, 0x00, 0x0E, 0x7C, 0x02, 0xFF, 0x3E, 0x79, 0xFA, 0x03,
    0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82};  // 1x1: FFFF 8080 0
constexpr std::array<std::uint8_t, 33> kHugeHeader{
    0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00,
    0x0D, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x4E, 0x20, 0x00, 0x00,
    0x00, 0x01, 0x08, 0x06, 0x00, 0x00, 0x00, 0x3B, 0xB4, 0x9E, 0x8E};  // IHDR only, 20000x1

// Every channel varies, including alpha, so a channel mix-up cannot round-trip.
Image Sample() {
  Image image(7, 5);
  for (int y = 0; y < image.Height(); ++y) {
    for (int x = 0; x < image.Width(); ++x) {
      image.At(x, y) = {static_cast<std::uint8_t>(x * 40), static_cast<std::uint8_t>(y * 60),
                        static_cast<std::uint8_t>((x + y) * 17),
                        static_cast<std::uint8_t>(255 - (x * y * 7))};
    }
  }
  return image;
}

// FNV-1a: a fingerprint of the encoded bytes, stable across platforms.
std::uint64_t Fingerprint(std::span<const std::uint8_t> bytes) {
  std::uint64_t hash = 0xCBF29CE484222325ULL;
  for (const std::uint8_t byte : bytes) {
    hash = (hash ^ byte) * 0x100000001B3ULL;
  }
  return hash;
}

TEST(EncodePng, RoundTripsEveryChannel) {
  const Expected<std::vector<std::uint8_t>> png = EncodePng(Sample());
  ASSERT_TRUE(png) << png.error().message;
  const Expected<Image> decoded = DecodePng(*png);
  ASSERT_TRUE(decoded) << decoded.error().message;
  EXPECT_EQ(*decoded, Sample());
}

TEST(EncodePng, WritesAPngSignature) {
  const std::vector<std::uint8_t> png = ValueOf(EncodePng(Image(1, 1)));
  ASSERT_GE(png.size(), 8U);
  EXPECT_EQ(png[0], 0x89);
  EXPECT_EQ(std::string(png.begin() + 1, png.begin() + 4), "PNG");
}

TEST(EncodePng, IsByteIdenticalForEqualImages) {
  const std::vector<std::uint8_t> png = ValueOf(EncodePng(Sample()));
  EXPECT_EQ(png, ValueOf(EncodePng(Sample())));
  // Pins the encoder output: baselines written on one platform must match on every other. If
  // stb is updated and this changes, every baseline PNG is rewritten byte-wise (not visually).
  EXPECT_EQ(png.size(), 107U);
  EXPECT_EQ(Fingerprint(png), 0x01267E51300C79B3ULL);
}

TEST(EncodePng, RejectsEmptyImages) {
  const Expected<std::vector<std::uint8_t>> png = EncodePng(Image());
  ASSERT_FALSE(png);
  EXPECT_EQ(png.error().code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(png.error().message, "Cannot encode an empty image as PNG");
}

TEST(DecodePng, ExpandsGrayscale) {
  const Image image = ValueOf(DecodePng(kGray8));
  ASSERT_EQ(image.Width(), 2);
  EXPECT_EQ(image.At(0, 0), (Rgba8{0, 0, 0, 255}));
  EXPECT_EQ(image.At(1, 0), (Rgba8{255, 255, 255, 255}));
}

TEST(DecodePng, ExpandsGrayscaleWithAlpha) {
  EXPECT_EQ(ValueOf(DecodePng(kGrayAlpha8)).At(0, 0), (Rgba8{200, 200, 200, 100}));
}

TEST(DecodePng, ReducesSixteenBitChannels) {
  EXPECT_EQ(ValueOf(DecodePng(kRgb16)).At(0, 0), (Rgba8{255, 128, 0, 255}));
}

TEST(DecodePng, RejectsDataWithoutSignature) {
  const std::array<std::uint8_t, 4> gif{'G', 'I', 'F', '8'};
  const Expected<Image> image = DecodePng(gif);
  ASSERT_FALSE(image);
  EXPECT_EQ(image.error().code, ErrorCode::kParse);
  EXPECT_EQ(image.error().message, "Not a PNG file (the PNG signature is missing)");
  EXPECT_FALSE(DecodePng({}));
}

TEST(DecodePng, RejectsTruncatedData) {
  const std::span<const std::uint8_t> header = std::span(kGray8).first(12);
  EXPECT_EQ(testing::ErrorOf(DecodePng(header)).message,
            "Truncated PNG: the image header is incomplete");
  const Expected<Image> image = DecodePng(std::span(kGray8).first(50));
  ASSERT_FALSE(image);
  EXPECT_EQ(image.error().code, ErrorCode::kParse);
  EXPECT_TRUE(image.error().message.starts_with("Corrupt or unsupported PNG data ("))
      << image.error().message;
}

// The PNG standard puts the image header first; Apple's CgBI variant (premultiplied, its
// channels swapped) puts its own chunk before it, whose bytes are no width or height.
TEST(DecodePng, RejectsDataWhoseFirstChunkIsNotTheHeader) {
  std::vector<std::uint8_t> png(kGray8.begin(), kGray8.begin() + 8);
  png.insert(png.end(),
             {0, 0, 0, 4, 'C', 'g', 'B', 'I', 0x50, 0x00, 0x20, 0x06, 0x1C, 0xCD, 0x80, 0x00});
  png.insert(png.end(), kGray8.begin() + 8, kGray8.end());
  const Expected<Image> image = DecodePng(png);
  ASSERT_FALSE(image);
  EXPECT_EQ(image.error().code, ErrorCode::kParse);
  EXPECT_EQ(image.error().message, "Not a standard PNG: its first chunk is not the image header");
}

TEST(DecodePng, RejectsOversizedImagesBeforeDecoding) {
  const Expected<Image> image = DecodePng(kHugeHeader);
  ASSERT_FALSE(image);
  EXPECT_EQ(image.error().code, ErrorCode::kUnsupported);
  EXPECT_EQ(image.error().message,
            "PNG of 20000x1 pixels exceeds the limit of 16384 pixels per side");
}

// 16384x16384 RGBA at 16 bits: within the size limit, but stb's int-sized buffer for the
// inflated data overflows and its allocation fails without a reason, which was formatted as a
// null string. Signature, IHDR, an IDAT of one byte and IEND (stb does not check CRCs): 58 bytes.
TEST(DecodePng, RejectsImagesWhoseDataStbCannotHold) {
  const std::vector<std::uint8_t> png{
      0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0,   0,   0,   13, 'I', 'H', 'D',
      'R',  0,    0,    0x40, 0,    0,    0,    0x40, 0,   16,  6,   0,  0,   0,   0,
      0,    0,    0,    0,    0,    0,    1,    'I',  'D', 'A', 'T', 0,  0,   0,   0,
      0,    0,    0,    0,    0,    'I',  'E',  'N',  'D', 0,   0,   0,  0};
  ASSERT_EQ(png.size(), 58U);
  const Expected<Image> image = DecodePng(png);
  ASSERT_FALSE(image);
  EXPECT_EQ(image.error().code, ErrorCode::kUnsupported);
  EXPECT_EQ(image.error().message,
            "PNG of 16384x16384 pixels at 16 bits per channel holds more than 2 GiB of image data");
}

TEST(PngFile, RoundTripsThroughTheFileSystem) {
  const testing::TempDir dir;
  const std::filesystem::path path = dir.Path() / "nested" / "story" / "dark.png";
  ASSERT_TRUE(WritePngFile(path, Sample()));
  const Expected<Image> image = ReadPngFile(path);
  ASSERT_TRUE(image) << image.error().message;
  EXPECT_EQ(*image, Sample());
}

TEST(PngFile, ReportsMissingFiles) {
  const testing::TempDir dir;
  const Expected<Image> image = ReadPngFile(dir.Path() / "missing.png");
  ASSERT_FALSE(image);
  EXPECT_EQ(image.error().code, ErrorCode::kNotFound);
}

TEST(PngFile, NamesTheFileInDecodeErrors) {
  const testing::TempDir dir;
  const std::filesystem::path path = dir.Path() / "notes.png";
  ASSERT_TRUE(WriteFileAtomic(path, std::string_view("not an image")));
  const Expected<Image> image = ReadPngFile(path);
  ASSERT_FALSE(image);
  EXPECT_EQ(image.error().code, ErrorCode::kParse);
  EXPECT_EQ(image.error().context, path.generic_string());
}

TEST(PngFile, NamesTheFileInEncodeErrors) {
  const testing::TempDir dir;
  const std::filesystem::path path = dir.Path() / "empty.png";
  const Expected<void> written = WritePngFile(path, Image());
  ASSERT_FALSE(written);
  EXPECT_EQ(written.error().context, path.generic_string());
  EXPECT_FALSE(std::filesystem::exists(path));
}

}  // namespace
}  // namespace dsb
