#include "dsb/base/type_name.h"

#include <gtest/gtest.h>

// The types live in a named namespace on purpose: the test checks qualified names.
// NOLINTBEGIN(misc-use-internal-linkage)
namespace sample::ui {
struct StatusBadgeProps {};
enum class Tone { kInfo };
template <class T>
struct Box {};
}  // namespace sample::ui
// NOLINTEND(misc-use-internal-linkage)

namespace dsb {
namespace {

TEST(TypeName, NamesFundamentalTypes) {
  EXPECT_EQ(TypeName<int>(), "int");
  EXPECT_EQ(TypeName<float>(), "float");
  EXPECT_EQ(TypeName<bool>(), "bool");
}

TEST(TypeName, NamesQualifiedUserTypes) {
  EXPECT_EQ(TypeName<sample::ui::StatusBadgeProps>(), "sample::ui::StatusBadgeProps");
  EXPECT_EQ(TypeName<sample::ui::Tone>(), "sample::ui::Tone");
}

TEST(TypeName, IsAvailableAtCompileTime) {
  static_assert(TypeName<sample::ui::Tone>() == "sample::ui::Tone");
}

TEST(UnqualifiedName, StripsNamespacesOutsideTemplateArguments) {
  EXPECT_EQ(UnqualifiedName("sample::ui::StatusBadgeProps"), "StatusBadgeProps");
  EXPECT_EQ(UnqualifiedName("Plain"), "Plain");
  EXPECT_EQ(UnqualifiedName("a::Box<b::C>"), "Box<b::C>");
  EXPECT_EQ(UnqualifiedName(TypeName<sample::ui::Box<sample::ui::Tone>>()),
            "Box<sample::ui::Tone>");
}

}  // namespace
}  // namespace dsb
