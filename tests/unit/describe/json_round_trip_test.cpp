// Values that must come back from their own JSON: the controls' structural edits send the whole
// args through ToJson and ApplyJson, so one value that does not loses every such edit.

#include <cstdint>
#include <limits>
#include <string_view>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/json_codec.h"
#include "dsb/describe/reflector.h"

#include "support/expected_access.h"
#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using dsb::testing::ValueOf;
using sample::BadgeProps;
using sample::CardProps;

Json Parse(std::string_view text) {
  return ValueOf(ParseJson(text));
}

// Enums whose underlying type std::in_range does not take (char), and one whose values reach
// past INT64_MAX, which the int64 of a field value holds as their bits.
enum class Align : char { kLeft = 'l', kRight = 'r' };
enum class Wide : std::uint64_t { kLow = 1, kHigh = 0x8000'0000'0000'0000ULL };

struct EdgeEnumProps {
  Align align = Align::kLeft;
  Wide wide = Wide::kLow;
};

template <class V>
void Describe(EdgeEnumProps& p, V& v) {
  v.field("align", p.align);
  v.field("wide", p.wide);
}

// FLT_MAX, which ImGui uses for "no limit", writes as 3.4028235e+38, a little above it: it must
// come back from its own JSON, or every structural edit of the controls is lost.
TEST(ApplyJson, TakesTheLargestFloatsBackFromTheirOwnJson) {
  constexpr float kMax = std::numeric_limits<float>::max();
  constexpr float kInfinity = std::numeric_limits<float>::infinity();
  CardProps changed;
  changed.accent = {kMax, -kMax, kInfinity, 1.0F};
  changed.padding = {kMax, -kInfinity};
  BadgeProps badge;
  badge.maxWidth = kMax;
  CardProps card;
  BadgeProps badge_props;
  ArgBuffers buffers;
  FieldTree card_tree = Reflect(card, buffers);
  FieldTree badge_tree = Reflect(badge_props, buffers);
  ASSERT_TRUE(ApplyJson(card_tree, ToJson(Reflect(changed)), buffers));
  ASSERT_TRUE(ApplyJson(badge_tree, ToJson(Reflect(badge)), buffers));
  EXPECT_EQ(card.accent.x, kMax);
  EXPECT_EQ(card.accent.y, -kMax);
  EXPECT_EQ(card.accent.z, kInfinity);
  EXPECT_EQ(card.padding.x, kMax);
  EXPECT_EQ(card.padding.y, -kInfinity);
  EXPECT_EQ(badge_props.maxWidth, kMax);
  // Past halfway to the next power of two it would round to infinity: too big.
  EXPECT_FALSE(ApplyJson(badge_tree, Parse(R"({"maxWidth":3.4028236e38})"), buffers));
  EXPECT_FALSE(ApplyJson(card_tree, Parse(R"({"padding":[3.4028236e38,0]})"), buffers));
}

// A null const char* reads as "": a structural edit of the controls, which sends the args back
// whole, must not turn it into a pointer to an empty string.
TEST(ApplyJson, KeepsANullStringNullWhenItsEmptyValueComesBack) {
  BadgeProps props;
  props.tooltip = nullptr;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  ASSERT_TRUE(ApplyJson(tree, ToJson(tree), buffers));
  EXPECT_EQ(props.tooltip, nullptr);
  ASSERT_TRUE(ApplyJson(tree, Parse(R"({"tooltip":"Waiting"})"), buffers));
  EXPECT_STREQ(props.tooltip, "Waiting");
  ASSERT_TRUE(ApplyJson(tree, Parse(R"({"tooltip":""})"), buffers));  // a string stays one
  ASSERT_NE(props.tooltip, nullptr);
  EXPECT_STREQ(props.tooltip, "");
}

TEST(ApplyJson, TakesBackEnumsOfEveryUnderlyingType) {
  EdgeEnumProps changed;
  changed.align = Align::kRight;
  changed.wide = Wide::kHigh;
  EdgeEnumProps props;
  ArgBuffers buffers;
  FieldTree tree = Reflect(props, buffers);
  ASSERT_TRUE(ApplyJson(tree, ToJson(Reflect(changed)), buffers));
  EXPECT_EQ(props.align, Align::kRight);
  EXPECT_EQ(props.wide, Wide::kHigh);
  EXPECT_FALSE(ApplyJson(tree, Parse(R"({"align":300})"), buffers));  // past what a char holds
}

}  // namespace
}  // namespace dsb::describe
