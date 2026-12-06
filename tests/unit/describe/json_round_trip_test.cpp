// Values that must come back from their own JSON: the controls' structural edits send the whole
// args through ToJson and ApplyJson, so one value that does not loses every such edit.

#include <limits>
#include <string_view>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/json_codec.h"
#include "dsb/describe/reflector.h"

#include "support/sample_components.h"

namespace dsb::describe {
namespace {

using sample::BadgeProps;
using sample::CardProps;

Json Parse(std::string_view text) {
  return ParseJson(text).value();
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

}  // namespace
}  // namespace dsb::describe
