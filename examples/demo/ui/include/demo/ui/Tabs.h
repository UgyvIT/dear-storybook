#pragma once

#include <array>
#include <span>
#include <string_view>

namespace demo::ui {

/// One tab of a Tabs row.
struct TabItem {
  std::string_view label;
  int badge = 0;  ///< A count after the label, such as unread items; 0 shows none.
  bool disabled = false;
};

template <class V>
void Describe(TabItem& t, V& v) {
  v.field("label", t.label).doc("One or two words.");
  v.field("badge", t.badge).range(0, 999).doc("A count after the label; 0 shows none.");
  v.field("disabled", t.disabled).doc("Shown but not selectable.");
}

/// The tabs of a Tabs row that names none.
inline constexpr std::array<TabItem, 2> kTabsDefaultItems{
    {{.label = "Overview"}, {.label = "Activity"}}};

struct TabsProps {
  std::span<const TabItem> tabs = kTabsDefaultItems;
  int active = 0;     ///< The index of the selected tab.
  bool fill = false;  ///< The tabs share the available width equally.
};

struct TabsResult {
  bool changed = false;  ///< The user selected another tab this frame.
  int active = 0;        ///< The selection after this frame: write it back into the props.
  int hovered = -1;      ///< The tab under the mouse, or -1.
};

/// A row of tabs over a line, for switching between views of the same subject. The selected
/// tab stands out by a neutral fill and a heavier label, never by a coloured strip. When the
/// row runs out of room the tabs narrow and their labels shorten, with the full label in a
/// tooltip. The row is controlled: it shows `active` and reports a new selection in the
/// result. `id` is the Dear ImGui id, unique in the window ("##project-views").
TabsResult Tabs(const char* id, const TabsProps& props = {});

template <class V>
void Describe(TabsProps& p, V& v) {
  v.field("tabs", p.tabs).doc("Two to about seven views of one subject.");
  v.field("active", p.active).range(0, 20).doc("The selected tab's index.");
  v.field("fill", p.fill).doc("Share the available width equally.");
}

}  // namespace demo::ui
