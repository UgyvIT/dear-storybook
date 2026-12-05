// Stories of demo::ui::StatusBadge: the default, a warning, text beyond maxWidth, every tone,
// and the outline style.

#include "demo/ui/StatusBadge.h"

#include <string_view>

#include <imgui.h>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::StatusBadge;
using ui::StatusBadgeProps;
using ui::Tone;

constexpr std::string_view kDoc =
    R"md(A status badge names the state of something, such as an order or a build, in a few words. The
tone colours the dot and the text, but the words carry the meaning, so the badge reads the same
without colour.

Badges are filled with a quiet tint by default; outlined badges suit dense tables where many
tints would be loud. Set `maxWidth` where space is tight: longer text ends in an ellipsis and
shows in full in a tooltip.

```cpp
demo::ui::StatusBadge("##status", {.text = "Waiting for truck", .tone = demo::ui::Tone::Warning});
```
)md";

void DrawBadge(StatusBadgeProps& props, dsb::Ctx& ctx) {
  if (StatusBadge("##badge", props).clicked) {
    ctx.Action("clicked", props.text);
  }
}

// Every tone, filled in the first row and outlined in the second; the names are the texts.
void DrawAllTones(StatusBadgeProps& props, dsb::Ctx& ctx) {
  for (const bool filled : {true, false}) {
    ImGui::PushID(filled ? "filled" : "outline");
    for (const Tone tone : dsb::EnumValues<Tone>()) {
      StatusBadgeProps shown = props;
      shown.tone = tone;
      shown.filled = filled;
      shown.text = dsb::EnumName(tone);
      if (tone != Tone::Neutral) {
        ImGui::SameLine();
      }
      if (StatusBadge(dsb::Id(tone), shown).clicked) {
        ctx.Action("clicked", shown.text);
      }
    }
    ImGui::PopID();
  }
}

const dsb::Component<StatusBadgeProps> kStatusBadge{
    .title = "Display/Status badge",
    .doc = kDoc,
    .render = DrawBadge,
    .stories = {
        {.name = "Default"},
        {.name = "Warning",
         .args =
             [](StatusBadgeProps& p) {
               p.tone = Tone::Warning;
               p.text = "Waiting for truck";
             }},
        {.name = "Truncated long text",
         .doc = "Text beyond maxWidth ends in an ellipsis; hovering shows all of it.",
         .args =
             [](StatusBadgeProps& p) {
               p.text = "Waiting for the truck from the northern warehouse";
               p.maxWidth = 160.0F;
             }},
        {.name = "All tones", .doc = "Every tone, filled and outlined.", .render = DrawAllTones},
        {.name = "Outline",
         .args =
             [](StatusBadgeProps& p) {
               p.filled = false;
               p.tone = Tone::Success;
               p.text = "Delivered";
             }},
    }};

}  // namespace
}  // namespace demo::storybook
