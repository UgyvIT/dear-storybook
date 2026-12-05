// Stories of demo::ui::Switch: off, on, disabled and small. The render writes a flip back into
// the props, so the controls follow the canvas.

#include "demo/ui/Switch.h"

#include <string_view>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::Switch;
using ui::SwitchProps;

constexpr std::string_view kDoc =
    R"md(A switch turns a setting on or off with immediate effect, like a light switch. For options a
form submits later, use a checkbox. Name the setting in the label, without "on" or "off": the
thumb's position and the fill show the state.

The switch is controlled: it draws `on` and reports a flip, and the caller stores the new value.
`Small` fits dense settings lists and table rows.

```cpp
const auto updates = demo::ui::Switch("##updates", {.on = settings.autoUpdate});
if (updates.changed) {
  settings.autoUpdate = updates.on;
}
```
)md";

void DrawSwitch(SwitchProps& props, dsb::Ctx& ctx) {
  const ui::SwitchResult result = Switch("##switch", props);
  if (result.changed) {
    props.on = result.on;
    ctx.Action("toggled", result.on ? "on" : "off");
  }
}

const dsb::Component<SwitchProps> kSwitch{
    .title = "Inputs/Switch",
    .doc = kDoc,
    .render = DrawSwitch,
    .stories = {
        {.name = "Off"},
        {.name = "On", .args = [](SwitchProps& p) { p.on = true; }},
        {.name = "Disabled",
         .args =
             [](SwitchProps& p) {
               p.label = "Managed by your administrator";
               p.on = true;
               p.disabled = true;
             }},
        {.name = "Small",
         .args =
             [](SwitchProps& p) {
               p.label = "Compact rows";
               p.size = ui::Size::Small;
             }},
    }};

}  // namespace
}  // namespace demo::storybook
