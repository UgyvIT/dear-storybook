#include "dsb/services/docs_markdown.h"

#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "dsb/core/component.h"
#include "dsb/core/registry.h"

#include "support/fixture_storybook.h"
#include "support/golden.h"
#include "support/sample_components.h"

namespace dsb::services {
namespace {

using dsb::testing::MatchesGolden;

class DocsMarkdownTest : public ::testing::Test {
 protected:
  // The component's docs; the test fails if they cannot be built.
  [[nodiscard]] std::string Docs(std::string_view id) const {
    const ComponentEntry* component = stories_.Get().FindComponent(id);
    if (component == nullptr) {
      ADD_FAILURE() << "no component " << id;
      return {};
    }
    Expected<std::string> docs = ComponentDocsMarkdown(*component);
    if (!docs) {
      ADD_FAILURE() << docs.error().ToString();
      return {};
    }
    return std::move(docs).value();
  }

  dsb::testing::FixtureStorybook stories_;
};

TEST_F(DocsMarkdownTest, DocumentsAComponentWithSeveralStories) {
  EXPECT_TRUE(MatchesGolden("services/status_badge.md", Docs("display-status-badge")));
}

TEST_F(DocsMarkdownTest, DocumentsNestedMembers) {
  EXPECT_TRUE(MatchesGolden("services/card.md", Docs("layout-card")));
}

// Lists of structs document their element's members as C++ spells them: columns[].title.
TEST_F(DocsMarkdownTest, DocumentsTheMembersOfListElements) {
  Registry registry;
  {
    const ScopedRegistrationTarget target(registry);
    const Component<sample::TableProps> table{
        .title = "Data/Table", .render = [](sample::TableProps& /*props*/, Ctx& /*ctx*/) {}};
  }
  const ComponentEntry* component = registry.FindComponent("data-table");
  ASSERT_NE(component, nullptr);
  const Expected<std::string> docs = ComponentDocsMarkdown(*component);
  ASSERT_TRUE(docs) << docs.error().ToString();
  EXPECT_TRUE(MatchesGolden("services/table.md", *docs));
}

// Props without a single field.
struct NoProps {};

template <class V>
void Describe(NoProps& /*props*/, V& /*v*/) {}

// A component with nothing to set says so in place of an empty table.
TEST_F(DocsMarkdownTest, SaysWhenAComponentTakesNoProps) {
  Registry registry;
  {
    const ScopedRegistrationTarget target(registry);
    const Component<NoProps> divider{.title = "Layout/Divider",
                                     .render = [](NoProps& /*props*/, Ctx& /*ctx*/) {}};
  }
  const ComponentEntry* component = registry.FindComponent("layout-divider");
  ASSERT_NE(component, nullptr);
  const Expected<std::string> docs = ComponentDocsMarkdown(*component);
  ASSERT_TRUE(docs) << docs.error().ToString();
  const std::string text = docs.value_or(std::string());
  EXPECT_NE(text.find("## Props\n\nThe component takes no props.\n"), std::string::npos) << text;
  EXPECT_EQ(text.find("| Prop |"), std::string::npos);
}

TEST_F(DocsMarkdownTest, RefusesAComponentWithoutStories) {
  const ComponentEntry empty{.id = "x", .title = "X"};
  const Expected<std::string> docs = ComponentDocsMarkdown(empty);
  ASSERT_FALSE(docs);
  EXPECT_EQ(docs.error().code, ErrorCode::kInternal);
}

}  // namespace
}  // namespace dsb::services
