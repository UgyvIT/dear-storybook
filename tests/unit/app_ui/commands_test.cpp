#include "commands.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

namespace dsb::app_ui {
namespace {

Command Counting(std::string id, int& runs) {
  return Command{.id = std::move(id), .title = "Count", .run = [&runs] { ++runs; }};
}

TEST(CommandRegistry, ListsCommandsInRegistrationOrder) {
  CommandRegistry registry;
  int runs = 0;
  registry.Add(Counting("view.zoom-in", runs));
  registry.Add(Counting("app.palette", runs));
  std::vector<std::string> ids;
  for (const Command& command : registry.All()) {
    ids.push_back(command.id);
  }
  EXPECT_EQ(ids, (std::vector<std::string>{"view.zoom-in", "app.palette"}));
}

TEST(CommandRegistry, FindsCommandsById) {
  CommandRegistry registry;
  int runs = 0;
  registry.Add(Counting("app.palette", runs));
  ASSERT_NE(registry.Find("app.palette"), nullptr);
  EXPECT_EQ(registry.Find("app.palette")->title, "Count");
  EXPECT_EQ(registry.Find("app.missing"), nullptr);
}

TEST(CommandRegistry, RejectsDuplicateIdsAndIncompleteCommands) {
  CommandRegistry registry;
  int runs = 0;
  registry.Add(Counting("app.palette", runs));
  EXPECT_THROW(registry.Add(Counting("app.palette", runs)), std::logic_error);
  EXPECT_THROW(registry.Add(Counting("", runs)), std::logic_error);
  EXPECT_THROW(registry.Add(Command{.id = "app.nothing"}), std::logic_error);
  EXPECT_EQ(registry.All().size(), 1U);
}

TEST(CommandRegistry, RunsEnabledCommandsOnly) {
  CommandRegistry registry;
  int runs = 0;
  bool enabled = false;
  Command command = Counting("story.restart", runs);
  command.enabled = [&enabled] { return enabled; };
  registry.Add(std::move(command));

  EXPECT_FALSE(registry.Run("story.restart"));
  EXPECT_EQ(runs, 0);
  enabled = true;
  EXPECT_TRUE(registry.Run("story.restart"));
  EXPECT_EQ(runs, 1);
}

TEST(CommandRegistry, TreatsAMissingEnabledCheckAsAlwaysEnabled) {
  CommandRegistry registry;
  int runs = 0;
  registry.Add(Counting("app.palette", runs));
  const Command* command = registry.Find("app.palette");
  ASSERT_NE(command, nullptr);
  EXPECT_TRUE(CommandRegistry::IsEnabled(*command));
}

TEST(CommandRegistry, ReportsUnknownCommands) {
  CommandRegistry registry;
  EXPECT_FALSE(registry.Run("app.missing"));
}

TEST(CommandRegistry, SurvivesACommandThatRegistersMore) {
  CommandRegistry registry;
  int runs = 0;
  registry.Add(Command{.id = "app.grow", .title = "Grow", .run = [&registry, &runs] {
                         for (int i = 0; i < 16; ++i) {
                           registry.Add(Counting("app.extra-" + std::to_string(i), runs));
                         }
                       }});
  EXPECT_TRUE(registry.Run("app.grow"));
  EXPECT_EQ(registry.All().size(), 17U);
}

}  // namespace
}  // namespace dsb::app_ui
