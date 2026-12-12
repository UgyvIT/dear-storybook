// A small application type exercises the same field tree as a built-in value.
#include <optional>
#include <string>
#include <string_view>

#include <gtest/gtest.h>
#include <imgui.h>

#include "dsb/describe/cpp_initializer.h"
#include "dsb/describe/schema.h"

#include "controls_harness.h"

namespace dsb::describe {
namespace {

struct Amount {
  std::string digits = "0";
};

struct Form {
  Amount price;
  std::optional<Amount> fee;
};

template <class V>
void Describe(Form& form, V& visitor) {
  visitor.field("price", form.price);
  visitor.field("fee", form.fee);
}

}  // namespace

template <>
struct TextCodec<Amount> {
  static std::string Print(const Amount& amount) { return amount.digits; }

  static Expected<Amount> Parse(std::string_view text) {
    // Deliberately canonicalize a valid intermediate spelling.
    if (text == "1.0") {
      return Amount{"1"};
    }
    if (text.empty() || text.ends_with('.')
        || text.find_first_not_of("0123456789.") != std::string_view::npos) {
      return MakeError(ErrorCode::kInvalidArgument, "Invalid amount");
    }
    return Amount{std::string(text)};
  }

  static std::string Expression(std::string_view literal) {
    return "Amount{" + std::string(literal) + "}";
  }
};

namespace {

TEST(TextCodecTest, RoundTripsOptionalAndScalarWithStringSchema) {
  Form form;
  ArgBuffers buffers;
  auto fields = Reflect(form, buffers);
  const Json values = {{"price", "1.05"}, {"fee", "42"}};
  ASSERT_TRUE(ApplyJson(fields, values, buffers));
  EXPECT_EQ(ToJson(fields), values);
  const auto schema = BuildJsonSchema(fields, "Form", "");
  EXPECT_EQ(schema.at("properties").at("price").at("type"), "string");
}

TEST(TextCodecTest, RejectsInvalidValuesWithoutWritingOverThePreviousMember) {
  Form form;
  ArgBuffers buffers;
  auto fields = Reflect(form, buffers);
  const auto rejected = ApplyJson(fields, Json{{"price", "1."}}, buffers);
  ASSERT_FALSE(rejected);
  EXPECT_EQ(rejected.error().context, "/price");
  EXPECT_EQ(form.price.digits, "0");
}

TEST(TextCodecTest, PassesOnlyAnEscapedLiteralToTheInitializer) {
  Form form{.price = {"a\"b"}, .fee = Amount{"42"}};
  Form base;
  const auto code = BuildCppInitializer(Reflect(form), Reflect(base));
  ASSERT_EQ(code.designators.size(), 2U);
  EXPECT_EQ(code.designators.front(), R"(.price = Amount{"a\"b"})");
  EXPECT_EQ(code.designators.back(), R"(.fee = Amount{"42"})");
}

class CodecControlsTest : public ::testing::Test {
 protected:
  void SetUp() override {
    auto& input = panel_.Input();
    input.Frames(2);
    input.Tab(1);
    input.Press(dsb::testing::WithCtrl(ImGuiKey_A));
    input.Type("1");
    input.Type(".");
  }

  controls::testing::ControlsHarness<Form> panel_;
};

TEST_F(CodecControlsTest, PreservesTheActiveDraftAndCommitsOnEnter) {
  panel_.Input().Type("0");
  EXPECT_EQ(panel_.Value().price.digits, "0");
  panel_.Input().Type("5");
  panel_.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(panel_.Value().price.digits, "1.05");
  EXPECT_EQ(panel_.ChangedFrames(), 1);
}

TEST_F(CodecControlsTest, BlurCommitsACanonicalValue) {
  panel_.Input().Type("0");
  panel_.Input().Tab(1);
  EXPECT_EQ(panel_.Value().price.digits, "1");
}

TEST_F(CodecControlsTest, RejectsAnIncompleteDraft) {
  panel_.Input().Press(ImGuiKey_Enter);
  EXPECT_EQ(panel_.Value().price.digits, "0");
  EXPECT_EQ(panel_.ChangedFrames(), 0);
}

TEST_F(CodecControlsTest, EscapeRestoresTheOriginalValue) {
  panel_.Input().Type("5");
  panel_.Input().Press(ImGuiKey_Escape);
  EXPECT_EQ(panel_.Value().price.digits, "0");
  EXPECT_EQ(panel_.ChangedFrames(), 0);
}

}  // namespace
}  // namespace dsb::describe
