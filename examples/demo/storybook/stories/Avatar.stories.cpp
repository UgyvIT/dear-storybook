// Stories of demo::ui::Avatar: the default, every size, the square shape for teams, and a
// status dot.

#include "demo/ui/Avatar.h"

#include <string_view>

#include <imgui.h>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::Avatar;
using ui::AvatarProps;

constexpr std::string_view kDoc =
    R"md(An avatar stands for a person or a team where a photo would go: their initials in a tinted
disc, with the full name in a tooltip. It is as tall as a control of the same size, so it lines
up with buttons and fields in a row.

Use the **square** shape for teams and organisations. A **status** dot at the bottom right, such
as `Tone::Success` for someone online, needs words elsewhere too: the colour alone does not say
what it means.

```cpp
demo::ui::Avatar("##owner", {.name = project.ownerName, .status = demo::ui::Tone::Success});
```
)md";

void DrawAvatar(AvatarProps& props, dsb::Ctx& ctx) {
  if (Avatar("##avatar", props).clicked) {
    ctx.Action("clicked", props.name);
  }
}

// Every size in a row, from small to large.
void DrawSizes(AvatarProps& props, dsb::Ctx& ctx) {
  for (const ui::Size size : dsb::EnumValues<ui::Size>()) {
    AvatarProps shown = props;
    shown.size = size;
    if (size != ui::Size::Small) {
      ImGui::SameLine();
    }
    if (Avatar(dsb::Id(size), shown).clicked) {
      ctx.Action("clicked", dsb::EnumName(size));
    }
  }
}

const dsb::Component<AvatarProps> kAvatar{
    .title = "Display/Avatar",
    .doc = kDoc,
    .render = DrawAvatar,
    .stories = {
        {.name = "Default"},
        {.name = "Sizes", .doc = "Small, Medium and Large.", .render = DrawSizes},
        {.name = "Square",
         .args =
             [](AvatarProps& p) {
               p.name = "Northwind Traders";
               p.square = true;
             }},
        {.name = "With status",
         .doc = "A Success dot, as for someone online.",
         .args = [](AvatarProps& p) { p.status = ui::Tone::Success; }},
    }};

}  // namespace
}  // namespace demo::storybook
