// Stories of demo::ui::Tabs: two tabs, a row of many that narrows to fit, badges with counts,
// and a disabled tab.

#include "demo/ui/Tabs.h"

#include <array>
#include <cstddef>
#include <string_view>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::TabItem;
using ui::Tabs;
using ui::TabsProps;

constexpr std::string_view kDoc =
    R"md(Tabs switch between views of the same subject (a project's overview, activity and settings)
without leaving the page. The selected tab stands out by a neutral fill and a heavier label;
the line under the row joins it to the view below.

Keep labels to one or two words and the row to about seven tabs. When the row runs out of room
the tabs narrow and long labels shorten, with the full label in a tooltip. A **badge** counts
what is new in a view; a **disabled** tab shows a view that exists but is not available yet.
The row is controlled: write `active` back from the result.

```cpp
const auto tabs = demo::ui::Tabs("##views", {.tabs = kViews, .active = view});
view = tabs.active;
```
)md";

constexpr std::array<TabItem, 7> kManyTabs{{{.label = "Overview"},
                                            {.label = "Activity"},
                                            {.label = "Members"},
                                            {.label = "Milestones"},
                                            {.label = "Integrations and webhooks"},
                                            {.label = "Billing"},
                                            {.label = "Settings"}}};

constexpr std::array<TabItem, 3> kInboxTabs{
    {{.label = "Inbox", .badge = 12}, {.label = "Mentions", .badge = 3}, {.label = "Archive"}}};

constexpr std::array<TabItem, 3> kDisabledTabs{
    {{.label = "Overview"}, {.label = "Reports", .disabled = true}, {.label = "Settings"}}};

// The row is controlled: the selection is written back, so clicking a tab selects it.
void DrawTabs(TabsProps& props, dsb::Ctx& ctx) {
  const ui::TabsResult result = Tabs("##tabs", props);
  if (result.changed) {
    props.active = result.active;
    ctx.Action("changed", props.tabs[static_cast<std::size_t>(result.active)].label);
  }
}

const dsb::Component<TabsProps> kTabs{
    .title = "Navigation/Tabs",
    .doc = kDoc,
    .render = DrawTabs,
    .stories =
        {
            {.name = "Two tabs"},
            {.name = "Many tabs",
             .doc = "Seven tabs in 560 px: only the longest label shortens, with a tooltip.",
             .args =
                 [](TabsProps& p) {
                   p.tabs = kManyTabs;
                   p.active = 2;
                 },
             .decorators = {.container_width = 560.0F}},
            {.name = "With badges", .args = [](TabsProps& p) { p.tabs = kInboxTabs; }},
            {.name = "Disabled tab", .args = [](TabsProps& p) { p.tabs = kDisabledTabs; }},
        },
    .decorators = {.container_width = 480.0F}};

}  // namespace
}  // namespace demo::storybook
