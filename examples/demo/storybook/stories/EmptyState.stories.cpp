// Stories of demo::ui::EmptyState: the default, one with an icon and an action, and the compact
// variant for panels.

#include "demo/ui/EmptyState.h"

#include <string>
#include <string_view>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"
#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::EmptyState;
using ui::EmptyStateProps;

constexpr std::string_view kDoc =
    R"md(An empty state fills a view that has nothing to show yet, so it never looks broken: a list
before its first item, a search without results, a panel without a selection. The title says
what is missing; the message says why, and what to do about it.

Offer the way out as an action ("Create project") when there is one. The icon is optional and
comes from the host's icon font. Use `compact` inside panels and table bodies.

```cpp
if (projects.empty()) {
  demo::ui::EmptyState("##projects", {.actionLabel = "Create project"});
}
```
)md";

// The icon prop is a view, so the glyph's text needs static storage.
std::string_view Glyph(char32_t code_point) {
  static const std::string kFolder = dsb::assets::IconUtf8(dsb::icons::kFolderOpen);
  static const std::string kSearch = dsb::assets::IconUtf8(dsb::icons::kSearchX);
  return code_point == dsb::icons::kSearchX ? kSearch : kFolder;
}

void DrawEmptyState(EmptyStateProps& props, dsb::Ctx& ctx) {
  if (EmptyState("##empty", props).actionClicked) {
    ctx.Action("clicked", props.actionLabel);
  }
}

const dsb::Component<EmptyStateProps> kEmptyState{
    .title = "Feedback/Empty state",
    .doc = kDoc,
    .render = DrawEmptyState,
    .stories =
        {
            {.name = "Default"},
            {.name = "With action",
             .args =
                 [](EmptyStateProps& p) {
                   p.icon = Glyph(dsb::icons::kFolderOpen);
                   p.actionLabel = "Create project";
                 }},
            {.name = "Compact",
             .args =
                 [](EmptyStateProps& p) {
                   p.icon = Glyph(dsb::icons::kSearchX);
                   p.title = "No results";
                   p.message = "Try fewer words, or check the spelling.";
                   p.compact = true;
                 }},
        },
    .decorators = {.container_width = 400.0F}};

}  // namespace
}  // namespace demo::storybook
