#include "dsb/core/enum_helpers.h"

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "support/sample_components.h"

namespace dsb {
namespace {

using sample::Tone;

TEST(EnumValues, ListsEveryEnumeratorInValueOrder) {
  EXPECT_EQ(EnumValues<Tone>(), (std::vector<Tone>{Tone::Neutral, Tone::Info, Tone::Success,
                                                   Tone::Warning, Tone::Danger}));
}

TEST(EnumName, NamesEnumerators) {
  EXPECT_EQ(EnumName(Tone::Warning), "Warning");
  EXPECT_EQ(EnumName(static_cast<Tone>(42)), "");
}

TEST(Id, GivesEachEnumeratorAHiddenImGuiId) {
  EXPECT_STREQ(Id(Tone::Info), "##Info");
  EXPECT_STREQ(Id(static_cast<Tone>(42)), "##42");
}

TEST(Id, ReturnsPointersThatStayValid) {
  const char* first = Id(Tone::Danger);
  for (const Tone tone : EnumValues<Tone>()) {
    (void)Id(tone);
  }
  (void)Id(static_cast<Tone>(7));
  EXPECT_EQ(Id(Tone::Danger), first);
  EXPECT_STREQ(first, "##Danger");
}

}  // namespace
}  // namespace dsb
