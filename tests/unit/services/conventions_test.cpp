#include "dsb/services/conventions.h"

#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "config_test_files.h"
#include "support/temp_dir.h"

namespace dsb::services {
namespace {

TEST(Conventions, StateTheComponentContract) {
  const std::string_view contract = ComponentContractMarkdown();
  EXPECT_TRUE(contract.starts_with("# Component conventions\n"));
  for (const std::string_view part : {"Props struct", "Component function", "Result struct",
                                      "Describe function template", "## Stories"}) {
    EXPECT_NE(contract.find(part), std::string_view::npos) << part;
  }
  EXPECT_TRUE(contract.ends_with('\n'));
}

TEST(Conventions, AreTheContractAloneWithoutAProjectFile) {
  EXPECT_EQ(ConventionsMarkdown({}), ComponentContractMarkdown());
}

TEST(Conventions, AppendTheProjectsRules) {
  const dsb::testing::TempDir temp;
  testing::WriteFile(temp.Path() / "conventions.md", "- Text is at least 13 px.");
  const std::string markdown = ConventionsMarkdown(temp.Path() / "conventions.md");
  EXPECT_TRUE(markdown.starts_with(ComponentContractMarkdown()));
  EXPECT_TRUE(markdown.ends_with("\n# Project conventions\n\n- Text is at least 13 px.\n"));
}

TEST(Conventions, SayWhenTheProjectFileCannotBeRead) {
  const dsb::testing::TempDir temp;
  const std::string markdown = ConventionsMarkdown(temp.Path() / "missing.md");
  EXPECT_NE(markdown.find("could not be read"), std::string::npos);
  EXPECT_NE(markdown.find("missing.md"), std::string::npos);
}

}  // namespace
}  // namespace dsb::services
