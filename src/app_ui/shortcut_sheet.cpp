#include "shortcut_sheet.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "shortcuts.h"

namespace dsb::app_ui {
namespace {

// The group a command's id prefix belongs to; an unknown prefix titles its own group.
struct GroupName {
  std::string_view prefix;
  std::string_view title;
};

constexpr std::array<GroupName, 4> kGroupNames{{
    {.prefix = "sidebar", .title = "Stories"},
    {.prefix = "canvas", .title = "Canvas"},
    {.prefix = "story", .title = "Story"},
    {.prefix = "workbench", .title = "Workbench"},
}};

std::string GroupTitle(std::string_view id) {
  const std::string_view prefix = id.substr(0, id.find('.'));
  for (const GroupName& name : kGroupNames) {
    if (name.prefix == prefix) {
      return std::string(name.title);
    }
  }
  std::string title(prefix);
  if (!title.empty() && title[0] >= 'a' && title[0] <= 'z') {
    title[0] = static_cast<char>(title[0] - 'a' + 'A');
  }
  return title;
}

ShortcutGroup& GroupFor(std::vector<ShortcutGroup>& groups, const std::string& title) {
  const auto found = std::ranges::find(groups, title, &ShortcutGroup::title);
  if (found != groups.end()) {
    return *found;
  }
  return groups.emplace_back(ShortcutGroup{.title = title, .lines = {}});
}

// What the panels handle themselves, outside the command registry.
void AddPanelKeys(std::vector<ShortcutGroup>& groups) {
  ShortcutGroup& tree = GroupFor(groups, "Story tree");
  tree.lines.push_back(
      {.action = "Move",
       .keys = {FormatChord(shortcut::kTreeUp), FormatChord(shortcut::kTreeDown)}});
  tree.lines.push_back(
      {.action = "Collapse or expand",
       .keys = {FormatChord(shortcut::kTreeCollapse), FormatChord(shortcut::kTreeExpand)}});
  tree.lines.push_back({.action = "Open", .keys = {FormatChord(shortcut::kTreeOpen)}});
  ShortcutGroup& canvas = GroupFor(groups, "Canvas");
  canvas.lines.push_back(
      {.action = "Zoom at the pointer", .keys = {FormatChord(ImGuiMod_Ctrl) + "+Wheel"}});
  canvas.lines.push_back({.action = "Pan", .keys = {"Middle drag"}});
  canvas.lines.push_back({.action = "Give the story the keyboard", .keys = {"Click"}});
  canvas.lines.push_back(
      {.action = "Take the keyboard back", .keys = {FormatChord(shortcut::kReleaseInput)}});
}

}  // namespace

std::size_t SplitColumns(std::span<const ShortcutGroup> groups) {
  // A group's height in lines, its title counted as one.
  const auto height = [](const ShortcutGroup& group) { return group.lines.size() + 1; };
  std::size_t total = 0;
  for (const ShortcutGroup& group : groups) {
    total += height(group);
  }
  std::size_t left = 0;
  std::size_t split = 0;
  // Into the left column while that keeps it nearer half the height than stopping would.
  while (split < groups.size() && (2 * left) + height(groups[split]) <= total) {
    left += height(groups[split]);
    ++split;
  }
  return std::max<std::size_t>(split, groups.empty() ? 0 : 1);
}

std::vector<ShortcutGroup> BuildShortcutSheet(std::span<const Command> commands) {
  std::vector<ShortcutGroup> groups;
  for (const Command& command : commands) {
    if (command.shortcut == ImGuiKey_None) {
      continue;
    }
    ShortcutLine line{.action = command.title, .keys = {FormatChord(command.shortcut)}};
    if (command.alternate_shortcut != ImGuiKey_None) {
      line.keys.push_back(FormatChord(command.alternate_shortcut));
    }
    GroupFor(groups, GroupTitle(command.id)).lines.push_back(std::move(line));
  }
  AddPanelKeys(groups);
  return groups;
}

}  // namespace dsb::app_ui
