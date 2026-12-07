// A hand-built story whose args factory gives nothing: every service refuses it with an error
// that names the story, and none of them dereferences the args it did not get.

#include <memory>
#include <string>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "dsb/core/args_instance.h"
#include "dsb/core/registry.h"
#include "dsb/services/workbench_service.h"

namespace dsb::services {
namespace {

constexpr std::string_view kComponent = "hand-built";
constexpr std::string_view kStory = "hand-built--default";

class WorkbenchNoArgsTest : public ::testing::Test {
 protected:
  WorkbenchNoArgsTest() : service_(Stories(registry_), nullptr, ProjectConfig{}) {}

  static const Registry& Stories(Registry& registry) {
    ComponentEntry entry{.title = "Hand built", .props_type = "Props", .has_render = true};
    entry.stories.push_back(
        {.name = "Default", .make_args = [] { return std::unique_ptr<ArgsInstance>(); }});
    EXPECT_TRUE(registry.Add(std::move(entry)));
    return registry;
  }

  // Whether `result` failed with an error that names the story.
  template <class Result>
  static bool NamesTheStory(const Result& result) {
    return !result && result.error().message.find(kStory) != std::string::npos;
  }

  Registry registry_;
  WorkbenchService service_;
};

TEST_F(WorkbenchNoArgsTest, RefusesToDescribeTheStory) {
  EXPECT_TRUE(NamesTheStory(service_.GetStory(kStory)));
  EXPECT_TRUE(NamesTheStory(service_.Schema(kStory)));
  EXPECT_TRUE(NamesTheStory(service_.Schema(kComponent)));
  EXPECT_TRUE(NamesTheStory(service_.ComponentDocs(kComponent)));
}

// A matrix fails once, as for args that do not fit, rather than in every cell.
TEST_F(WorkbenchNoArgsTest, RefusesToDrawTheStory) {
  EXPECT_TRUE(NamesTheStory(service_.Render({.story = std::string(kStory)})));
  EXPECT_TRUE(NamesTheStory(service_.OpenSession({.story = std::string(kStory)})));
  EXPECT_TRUE(NamesTheStory(
      service_.RenderMatrix({.story = std::string(kStory), .modes = {"dark,light"}})));
}

}  // namespace
}  // namespace dsb::services
