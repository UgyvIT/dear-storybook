// Stories of demo::ui::Select: the placeholder, a choice, disabled, and options too long for the
// field. The render writes a new choice back into the props.

#include "demo/ui/Select.h"

#include <array>
#include <cstddef>
#include <string_view>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::Select;
using ui::SelectProps;

constexpr std::string_view kDoc =
    R"md(A select chooses one option from a list that opens under the field. Use it when the options
are too many to show at once; for two to about seven options that should stay visible, a radio
group is clearer. Until something is chosen, the field shows the placeholder in a muted colour.

A choice too long for the field ends in an ellipsis and shows in full in a tooltip; the open
list grows to fit its longest option. The select is controlled: it shows `selected` (an index
into `options`, or -1) and reports a new choice, and the caller stores it.

```cpp
const auto country = demo::ui::Select("##country", {.selected = address.country});
if (country.changed) {
  address.country = country.selected;
}
```
)md";

// Options are views, so their text needs static storage.
constexpr std::array<std::string_view, 4> kPlans{
    "Starter: one project, community support",
    "Team: ten projects, email support within two working days",
    "Business: unlimited projects, phone support and a named contact",
    "Enterprise: everything in Business, on your own servers"};

void DrawSelect(SelectProps& props, dsb::Ctx& ctx) {
  const ui::SelectResult result = Select("##select", props);
  if (result.changed) {
    props.selected = result.selected;
    ctx.Action("selected", props.options[static_cast<std::size_t>(result.selected)]);
  }
}

const dsb::Component<SelectProps> kSelect{
    .title = "Inputs/Select",
    .doc = kDoc,
    .render = DrawSelect,
    .stories = {
        {.name = "Placeholder"},
        {.name = "Selected", .args = [](SelectProps& p) { p.selected = 3; }},
        {.name = "Disabled",
         .args =
             [](SelectProps& p) {
               p.selected = 2;
               p.disabled = true;
             }},
        {.name = "Long options",
         .doc = "The choice ends in an ellipsis; hovering the field shows all of it.",
         .args =
             [](SelectProps& p) {
               p.label = "Plan";
               p.options = kPlans;
               p.selected = 1;
               p.placeholder = "Choose a plan";
             }},
    }};

}  // namespace
}  // namespace demo::storybook
