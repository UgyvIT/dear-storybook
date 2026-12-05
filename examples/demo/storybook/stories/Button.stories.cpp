// Stories of demo::ui::Button: one per variant and state, every variant in every size, and a
// label too long for its button.

#include "demo/ui/Button.h"

#include <string>
#include <string_view>

#include <imgui.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"
#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::Button;
using ui::ButtonProps;
using ui::ButtonVariant;

constexpr std::string_view kDoc =
    R"md(Buttons start actions. A view has at most one **Primary** button, for the action most people
take next; every other action is **Secondary**. **Ghost** buttons suit toolbars and dense
layouts, and **Danger** marks actions that destroy data.

Write the label as a verb ("Save changes", not "OK"). A label that does not fit ends in an
ellipsis and shows in full in a tooltip. While work runs, set `loading`: the button keeps its
size, shows a spinner and ignores clicks.

```cpp
if (demo::ui::Button("##save", {.label = "Save changes"}).clicked) {
  Save();
}
```
)md";

// The icon prop is a view, so the glyph's text needs static storage.
std::string_view DownloadIcon() {
  static const std::string kGlyph = dsb::assets::IconUtf8(dsb::icons::kDownload);
  return kGlyph;
}

// The workbench's forced "loading" state shows the spinner, as the loading prop does.
void DrawButton(ButtonProps& props, dsb::Ctx& ctx) {
  ButtonProps shown = props;
  shown.loading = props.loading || ctx.Forced().loading;
  if (Button("##button", shown).clicked) {
    ctx.Action("clicked", props.label);
  }
}

// Every variant, one row per size. The first button is the target of forced states.
void DrawAllVariants(ButtonProps& props, dsb::Ctx& ctx) {
  for (const ui::Size size : dsb::EnumValues<ui::Size>()) {
    ImGui::PushID(static_cast<int>(size));
    for (const ButtonVariant variant : dsb::EnumValues<ButtonVariant>()) {
      ButtonProps shown = props;
      shown.size = size;
      shown.variant = variant;
      shown.label = dsb::EnumName(variant);
      if (variant != ButtonVariant::Primary) {
        ImGui::SameLine();
      }
      if (Button(dsb::Id(variant), shown).clicked) {
        ctx.Action("clicked", shown.label);
      }
      if (size == ui::Size::Small && variant == ButtonVariant::Primary) {
        ctx.MarkTarget();
      }
    }
    ImGui::PopID();
  }
}

const dsb::Component<ButtonProps> kButton{
    .title = "Actions/Button",
    .doc = kDoc,
    .render = DrawButton,
    .stories = {
        {.name = "Default"},
        {.name = "Secondary",
         .args =
             [](ButtonProps& p) {
               p.variant = ButtonVariant::Secondary;
               p.label = "Cancel";
             }},
        {.name = "Ghost",
         .args =
             [](ButtonProps& p) {
               p.variant = ButtonVariant::Ghost;
               p.label = "Learn more";
             }},
        {.name = "Danger",
         .args =
             [](ButtonProps& p) {
               p.variant = ButtonVariant::Danger;
               p.label = "Delete project";
             }},
        {.name = "With icon",
         .args =
             [](ButtonProps& p) {
               p.icon = DownloadIcon();
               p.label = "Download";
             }},
        {.name = "Loading",
         .doc = "The spinner turns with the story clock and stands still with reduced motion.",
         .args =
             [](ButtonProps& p) {
               p.loading = true;
               p.label = "Saving";
             }},
        {.name = "Disabled", .args = [](ButtonProps& p) { p.disabled = true; }},
        {.name = "All variants",
         .doc = "Every variant in every size; the labels name the variants.",
         .render = DrawAllVariants},
        {.name = "Long label",
         .doc = "A full-width button in a narrow container shortens its label.",
         .args =
             [](ButtonProps& p) {
               p.label = "Export the quarterly report and send it to finance";
               p.fullWidth = true;
             },
         .decorators = {.container_width = 240.0F}},
    }};

}  // namespace
}  // namespace demo::storybook
