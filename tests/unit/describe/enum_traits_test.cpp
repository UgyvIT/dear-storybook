#include "dsb/describe/enum_traits.h"

#include <cstdint>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "support/sample_components.h"

// Component-library style enums (as in the spec), in a named namespace on purpose: the tests
// check qualified names and enumerator spelling. sample::Tone is the shared one: a second
// definition here would be an ODR violation the moment the two differed.
// NOLINTBEGIN(readability-identifier-naming,misc-use-internal-linkage)
namespace sample {
enum class Sparse : std::int16_t { Low = -5, Mid = 0, High = 40 };
enum class HttpStatus : std::uint16_t { Ok = 200, NotFound = 404 };
}  // namespace sample
// NOLINTEND(readability-identifier-naming,misc-use-internal-linkage)

// HttpStatus lies outside magic_enum's default range: describe it by hand.
template <>
struct dsb::describe::EnumTraits<sample::HttpStatus> {
  static EnumInfo Make() {
    return EnumInfo{"HttpStatus", "sample::HttpStatus", {{"Ok", 200}, {"NotFound", 404}}};
  }
};

namespace dsb::describe {
namespace {

TEST(EnumInfoOf, ListsEnumeratorsInValueOrder) {
  const EnumInfo& info = EnumInfoOf<sample::Tone>();
  EXPECT_EQ(info.type_name, "Tone");
  EXPECT_EQ(info.qualified_name, "sample::Tone");
  EXPECT_EQ(info.Names(),
            (std::vector<std::string_view>{"Neutral", "Info", "Success", "Warning", "Danger"}));
  EXPECT_EQ(info.entries[3], (EnumEntry{"Warning", 3}));
}

TEST(EnumInfoOf, HandlesNegativeAndSparseValues) {
  const EnumInfo& info = EnumInfoOf<sample::Sparse>();
  ASSERT_EQ(info.entries.size(), 3U);
  EXPECT_EQ(info.entries[0], (EnumEntry{"Low", -5}));
  EXPECT_EQ(info.entries[2], (EnumEntry{"High", 40}));
}

TEST(EnumInfoOf, IsBuiltOnceAndShared) {
  EXPECT_EQ(&EnumInfoOf<sample::Tone>(), &EnumInfoOf<sample::Tone>());
}

TEST(EnumInfoOf, UsesSpecializedTraits) {
  const EnumInfo& info = EnumInfoOf<sample::HttpStatus>();
  ASSERT_NE(info.FindByName("NotFound"), nullptr);
  EXPECT_EQ(info.FindByName("NotFound")->value, 404);
}

TEST(EnumInfo, FindsEntriesByNameAndValue) {
  const EnumInfo& info = EnumInfoOf<sample::Tone>();
  ASSERT_NE(info.FindByName("Success"), nullptr);
  EXPECT_EQ(info.FindByName("Success")->value, 2);
  ASSERT_NE(info.FindByValue(4), nullptr);
  EXPECT_EQ(info.FindByValue(4)->name, "Danger");
  EXPECT_EQ(info.FindByName("success"), nullptr);  // names are case-sensitive C++ identifiers
  EXPECT_EQ(info.FindByValue(99), nullptr);
}

}  // namespace
}  // namespace dsb::describe
