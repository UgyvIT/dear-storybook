// Stories of demo::ui::Checkbox: each state, and a description under the label. The render
// writes a toggle back into the props, so the controls follow the canvas.

#include "demo/ui/Checkbox.h"

#include <string_view>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::Checkbox;
using ui::CheckboxProps;

constexpr std::string_view kDoc =
    R"md(A checkbox turns one option on or off. Write the label as a statement of what checking it
does ("Email me about new releases"), so it reads correctly in both states. Use a switch instead
for settings that take effect at once.

An **indeterminate** box stands for a group whose items are partly checked, such as "Select all"
above a list; a click checks it. The checkbox is controlled: it draws `checked` and reports a
toggle, and the caller stores the new value.

```cpp
const auto box = demo::ui::Checkbox("##releases", {.checked = settings.releaseEmails});
if (box.changed) {
  settings.releaseEmails = box.checked;
}
```
)md";

// Controlled state: a toggle is written back into the live props, as an application would
// store it.
void DrawCheckbox(CheckboxProps& props, dsb::Ctx& ctx) {
  const ui::CheckboxResult result = Checkbox("##checkbox", props);
  if (result.changed) {
    props.checked = result.checked;
    props.indeterminate = false;
    ctx.Action("toggled", result.checked ? "checked" : "unchecked");
  }
}

const dsb::Component<CheckboxProps> kCheckbox{
    .title = "Inputs/Checkbox",
    .doc = kDoc,
    .render = DrawCheckbox,
    .stories = {
        {.name = "Unchecked"},
        {.name = "Checked", .args = [](CheckboxProps& p) { p.checked = true; }},
        {.name = "Indeterminate",
         .doc = "Some of the items the box stands for are checked; a click checks all.",
         .args =
             [](CheckboxProps& p) {
               p.label = "Select all orders";
               p.indeterminate = true;
             }},
        {.name = "Disabled",
         .args =
             [](CheckboxProps& p) {
               p.label = "Keep a copy on the server";
               p.checked = true;
               p.disabled = true;
             }},
        {.name = "With description",
         .args =
             [](CheckboxProps& p) {
               p.description = "At most one email a month. Unsubscribe at any time.";
             }},
    }};

}  // namespace
}  // namespace demo::storybook
