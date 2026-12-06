#include "dsb/describe/type_traits.h"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "support/sample_components.h"

namespace dsb::describe {
namespace {

static_assert(Boolean<bool> && !Boolean<int>);
static_assert(SignedInteger<int> && SignedInteger<std::int8_t> && SignedInteger<long long>);
static_assert(UnsignedInteger<unsigned> && UnsignedInteger<std::uint8_t>);
static_assert(UnsignedInteger<std::uint64_t> && !UnsignedInteger<bool>);
static_assert(!SignedInteger<char> && !UnsignedInteger<char8_t> && !UnsignedInteger<char32_t>);
static_assert(!SignedInteger<wchar_t> && !UnsignedInteger<wchar_t>);
static_assert(Floating<float> && Floating<double> && !Floating<int>);
static_assert(Enumeration<sample::Tone> && !Enumeration<int>);
static_assert(StringLike<std::string> && StringLike<std::string_view> && StringLike<const char*>);
static_assert(!StringLike<char*>);
static_assert(Vec4Like<sample::Color> && !Vec2Like<sample::Color>);
static_assert(Vec2Like<sample::Size2> && !Vec4Like<sample::Size2>);
static_assert(HasDescribe<sample::CardFooter> && !HasDescribe<sample::Color>);
static_assert(OptionalType<std::optional<int>> && !OptionalType<int>);
static_assert(ListType<std::vector<int>> && ListType<std::span<const int>>);
static_assert(!ListType<std::string>);

TEST(CppTypeName, SpellsScalarTypes) {
  EXPECT_EQ(CppTypeName<float>(), "float");
  EXPECT_EQ(CppTypeName<std::uint8_t>(), "unsigned char");
  EXPECT_EQ(CppTypeName<std::string_view>(), "std::string_view");
  EXPECT_EQ(CppTypeName<const char*>(), "const char*");
}

TEST(CppTypeName, UsesUnqualifiedNamesForUserTypes) {
  EXPECT_EQ(CppTypeName<sample::Tone>(), "Tone");
  EXPECT_EQ(CppTypeName<sample::Color>(), "Color");
  EXPECT_EQ(CppTypeName<sample::CardFooter>(), "CardFooter");
}

TEST(CppTypeName, ComposesContainerNames) {
  EXPECT_EQ(CppTypeName<std::optional<sample::Tone>>(), "std::optional<Tone>");
  EXPECT_EQ((CppTypeName<std::span<const sample::Column>>()), "std::span<const Column>");
  EXPECT_EQ(CppTypeName<std::span<int>>(), "std::span<int>");
  EXPECT_EQ(CppTypeName<std::span<const char*>>(), "std::span<const char*>");
  EXPECT_EQ(CppTypeName<std::span<const char* const>>(), "std::span<const char* const>");
  EXPECT_EQ(CppTypeName<std::vector<std::vector<int>>>(), "std::vector<std::vector<int>>");
}

}  // namespace
}  // namespace dsb::describe
