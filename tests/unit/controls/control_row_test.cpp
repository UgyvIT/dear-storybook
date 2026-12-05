#include "control_row.h"

#include <gtest/gtest.h>

#include "dsb/describe/reflector.h"

#include "support/sample_components.h"

namespace dsb::controls {
namespace {

class IsModifiedTest : public ::testing::Test {
 protected:
  sample::TableProps props_;
  sample::TableProps defaults_;
  describe::ArgBuffers buffers_;
  describe::FieldTree tree_ = describe::Reflect(props_, buffers_);
  describe::FieldTree default_tree_ = describe::Reflect(defaults_);

  [[nodiscard]] bool Modified(const char* path) {
    return IsModified(*tree_.Find(path), default_tree_.Find(path));
  }
};

TEST_F(IsModifiedTest, ComparesScalarsByValue) {
  EXPECT_FALSE(Modified("/weights/0"));
  ASSERT_TRUE(ApplyValue(*tree_.Find("/weights/0"), describe::FieldValue(0.5), buffers_));
  EXPECT_TRUE(Modified("/weights/0"));
}

TEST_F(IsModifiedTest, ComparesContainersByContent) {
  EXPECT_FALSE(Modified("/weights"));
  ASSERT_TRUE(ApplyValue(*tree_.Find("/weights/1"), describe::FieldValue(0.5), buffers_));
  EXPECT_TRUE(Modified("/weights"));
}

TEST_F(IsModifiedTest, IsFalseWithoutADefault) {
  EXPECT_FALSE(IsModified(*tree_.Find("/rows/0"), nullptr));
}

TEST_F(IsModifiedTest, RefusesValuesOfTheWrongType) {
  EXPECT_FALSE(ApplyValue(*tree_.Find("/weights/0"), describe::FieldValue(true), buffers_));
  EXPECT_FLOAT_EQ(props_.weights[0], 0.25F);
}

}  // namespace
}  // namespace dsb::controls
