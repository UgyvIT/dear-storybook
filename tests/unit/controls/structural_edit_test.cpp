#include "structural_edit.h"

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/describe/reflector.h"

#include "support/field_at.h"
#include "support/sample_components.h"

namespace dsb::controls {
namespace {

using dsb::testing::FieldAt;

class StructuralEditTest : public ::testing::Test {
 protected:
  [[nodiscard]] const describe::Field& Find(const char* path) const { return FieldAt(tree_, path); }

  sample::TableProps props_;
  describe::ArgBuffers buffers_;
  describe::FieldTree tree_ = describe::Reflect(props_, buffers_);
};

TEST_F(StructuralEditTest, ReplacesTheValueAtAPath) {
  const Json args = WithValueAt(tree_, "/footer/primaryLabel", "Go");
  EXPECT_EQ(args.at("footer").at("primaryLabel"), "Go");
  EXPECT_EQ(args.at("rows"), (Json{"A-1", "B-2"}));  // everything else is kept
}

TEST_F(StructuralEditTest, AppendsTheElementPrototype) {
  EXPECT_EQ(WithElementAdded(tree_, Find("/rows"))["rows"], (Json{"A-1", "B-2", ""}));
  const Json columns = WithElementAdded(tree_, Find("/columns"))["columns"];
  ASSERT_EQ(columns.size(), 3U);
  EXPECT_EQ(columns.at(2), (Json{{"title", "Column"}, {"width", 0.0}, {"sortable", true}}));
}

TEST_F(StructuralEditTest, RemovesAnElement) {
  EXPECT_EQ(WithElementRemoved(tree_, Find("/rows"), 0)["rows"], (Json{"B-2"}));
}

TEST_F(StructuralEditTest, MovesAnElementBothWays) {
  props_.rows = {"a", "b", "c"};
  tree_ = describe::Reflect(props_, buffers_);
  EXPECT_EQ(WithElementMoved(tree_, Find("/rows"), 0, 2)["rows"], (Json{"b", "c", "a"}));
  EXPECT_EQ(WithElementMoved(tree_, Find("/rows"), 2, 0)["rows"], (Json{"c", "a", "b"}));
}

TEST_F(StructuralEditTest, IgnoresIndicesOutOfRange) {
  EXPECT_EQ(WithElementRemoved(tree_, Find("/rows"), 7)["rows"], (Json{"A-1", "B-2"}));
  EXPECT_EQ(WithElementMoved(tree_, Find("/rows"), 0, 9)["rows"], (Json{"A-1", "B-2"}));
}

TEST_F(StructuralEditTest, EngagesAndClearsAnOptional) {
  EXPECT_EQ(WithOptionalEngaged(tree_, Find("/highlight"), true)["highlight"], 0.0);
  EXPECT_TRUE(WithOptionalEngaged(tree_, Find("/footer"), false)["footer"].is_null());
}

}  // namespace
}  // namespace dsb::controls
