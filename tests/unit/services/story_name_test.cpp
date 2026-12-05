#include "story_name.h"

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/services/dto_save_story.h"

namespace dsb::services {
namespace {

// The error of a name that must be refused.
Error Refusal(std::string_view name) {
  const Expected<std::string> checked = CheckStoryName(name);
  if (checked) {
    ADD_FAILURE() << "accepted '" << *checked << "'";
    return {};
  }
  return checked.error();
}

ComponentEntry Badge() {
  ComponentEntry badge{.title = "Display/Status badge"};
  badge.stories.push_back({.id = "display-status-badge--long-text", .name = "Long text"});
  return badge;
}

TEST(CheckStoryName, TrimsTheName) {
  EXPECT_EQ(CheckStoryName("  Waiting for truck\t").value_or(std::string()), "Waiting for truck");
  EXPECT_EQ(CheckStoryName("Hosszú szöveg").value_or(std::string()), "Hosszú szöveg");
}

TEST(CheckStoryName, RefusesAnEmptyName) {
  for (const std::string_view name : {"", "   ", "\t"}) {
    const Error error = Refusal(name);
    EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
    EXPECT_EQ(error.message, "The new story needs a name");
    EXPECT_EQ(error.context, name);
  }
}

TEST(CheckStoryName, AcceptsAtMostTheLimitInBytes) {
  const std::string longest(kMaxStoryNameBytes, 'a');
  EXPECT_EQ(CheckStoryName(" " + longest + " ").value_or(std::string()), longest);
  const Error error = Refusal(longest + "b");
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(error.message, "The story name is 81 bytes long; at most 80 are allowed");
  // Bytes, not characters: 41 two-byte letters are too long.
  std::string accented;
  for (int i = 0; i < 41; ++i) {
    accented += "é";
  }
  EXPECT_EQ(Refusal(accented).code, ErrorCode::kInvalidArgument);
}

TEST(CheckStoryName, RefusesControlCharacters) {
  for (const std::string_view name : {"Waiting\nfor truck", "Wait\ting", "Wait\x7fing"}) {
    const Error error = Refusal(name);
    EXPECT_EQ(error.code, ErrorCode::kInvalidArgument) << name;
    EXPECT_EQ(error.message, "The story name must not contain control characters");
  }
}

TEST(CheckStoryName, RefusesMalformedUtf8) {
  const Error error = Refusal("Wait\xff");
  EXPECT_EQ(error.code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(error.message, "The story name is not valid UTF-8");
}

TEST(NewStoryId, DerivesTheIdFromTheTitleAndName) {
  EXPECT_EQ(NewStoryId(Badge(), "Waiting for truck").value_or(std::string()),
            "display-status-badge--waiting-for-truck");
}

TEST(NewStoryId, RefusesAnIdTheComponentHas) {
  const Expected<std::string> id = NewStoryId(Badge(), "Long-TEXT");
  ASSERT_FALSE(id);
  EXPECT_EQ(id.error().code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(id.error().message,
            "The name 'Long-TEXT' gives the id 'display-status-badge--long-text', which the "
            "story 'Long text' of 'Display/Status badge' already has; choose another name");
  EXPECT_EQ(id.error().context, "display-status-badge--long-text");
}

TEST(NewStoryId, RefusesAnIdTooLongForBaselineFiles) {
  const ComponentEntry long_title{.title = std::string(130, 'c')};
  const std::string name(kMaxStoryNameBytes, 'n');
  const Expected<std::string> id = NewStoryId(long_title, name);
  ASSERT_FALSE(id);
  EXPECT_EQ(id.error().code, ErrorCode::kInvalidArgument);
  EXPECT_TRUE(id.error().message.starts_with("The story id cannot name baseline files: "))
      << id.error().message;
  EXPECT_EQ(id.error().context, std::string(130, 'c') + "--" + name);
}

}  // namespace
}  // namespace dsb::services
