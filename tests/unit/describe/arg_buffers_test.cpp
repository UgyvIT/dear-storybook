#include "dsb/describe/arg_buffers.h"

#include <array>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

namespace dsb::describe {
namespace {

TEST(ArgBuffers, StoredStringsOutliveTheirSource) {
  ArgBuffers buffers;
  const int member = 0;
  std::string_view view;
  {
    std::string source = "temporary";
    view = buffers.StoreString(&member, source);
  }
  EXPECT_EQ(view, "temporary");
}

TEST(ArgBuffers, StoringAgainReplacesTheMembersBuffer) {
  ArgBuffers buffers;
  const int member = 0;
  (void)buffers.StoreString(&member, "first");
  const std::string_view second = buffers.StoreString(&member, "second");
  EXPECT_EQ(second, "second");
  EXPECT_EQ(buffers.StringCount(), 1U);
}

TEST(ArgBuffers, KeepsSeparateBuffersPerMember) {
  ArgBuffers buffers;
  const int a = 0;
  const int b = 0;
  const std::string_view first = buffers.StoreString(&a, "A");
  const std::string_view second = buffers.StoreString(&b, "B");
  EXPECT_EQ(first, "A");
  EXPECT_EQ(second, "B");
}

TEST(ArgBuffers, CStringsAreNullTerminated) {
  ArgBuffers buffers;
  const int member = 0;
  const char* text = buffers.StoreCString(&member, "abc");
  EXPECT_STREQ(text, "abc");
}

TEST(ArgBuffers, VectorsAreCreatedOncePerMember) {
  ArgBuffers buffers;
  const int member = 0;
  EXPECT_FALSE(buffers.HasVector(&member));
  std::vector<int>& first = buffers.VectorFor<int>(&member);
  first.push_back(7);
  const std::vector<int>& again = buffers.VectorFor<int>(&member);
  EXPECT_EQ(&first, &again);
  EXPECT_EQ(again.size(), 1U);
  EXPECT_TRUE(buffers.HasVector(&member));
}

TEST(ArgBuffers, AVectorOfAnotherTypeReplacesTheSlot) {
  ArgBuffers buffers;
  const int member = 0;
  buffers.VectorFor<int>(&member).push_back(1);
  EXPECT_TRUE(buffers.VectorFor<std::string>(&member).empty());
}

TEST(ArgBuffers, OwnsBoolsAsAddressableElements) {
  ArgBuffers buffers;
  const int member = 0;
  detail::BoolArray& owned = buffers.VectorFor<bool>(&member);
  const std::array values{true, false, true};
  owned.assign(values.begin(), values.end());
  owned.resize(4);
  const std::span<const bool> view(owned);
  EXPECT_EQ(std::vector<bool>(view.begin(), view.end()),
            (std::vector<bool>{true, false, true, false}));  // new elements are false
  owned.resize(1);
  ASSERT_EQ(owned.size(), 1U);
  EXPECT_TRUE(*owned.begin());
}

TEST(ArgBuffers, ClearDropsEverything) {
  ArgBuffers buffers;
  const int member = 0;
  (void)buffers.StoreString(&member, "x");
  buffers.VectorFor<int>(&member);
  buffers.Clear();
  EXPECT_EQ(buffers.StringCount(), 0U);
  EXPECT_FALSE(buffers.HasVector(&member));
}

}  // namespace
}  // namespace dsb::describe
