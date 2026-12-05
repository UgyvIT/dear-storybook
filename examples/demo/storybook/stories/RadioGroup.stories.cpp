// Stories of demo::ui::RadioGroup: a vertical and a horizontal group, a disabled one and a group
// with many options. The render writes a new choice back into the props.

#include "demo/ui/RadioGroup.h"

#include <array>
#include <cstddef>
#include <string_view>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::RadioGroup;
using ui::RadioGroupProps;

constexpr std::string_view kDoc =
    R"md(A radio group offers a few mutually exclusive options and keeps all of them in view. Use it for
two to about seven short, parallel options; a select suits longer lists. Lay two or three short
options out side by side with `horizontal`.

The group is controlled: it draws `selected` (an index into `options`, or -1 for none) and
reports a new choice, and the caller stores it.

```cpp
const auto delivery = demo::ui::RadioGroup("##delivery", {.selected = order.delivery});
if (delivery.changed) {
  order.delivery = delivery.selected;
}
```
)md";

// Options are views, so their text needs static storage.
constexpr std::array<std::string_view, 3> kRanges{"Day", "Week", "Month"};
constexpr std::array<std::string_view, 7> kRegions{
    "Europe (Frankfurt)",   "Europe (Stockholm)",    "US East (Virginia)",       "US West (Oregon)",
    "Asia Pacific (Tokyo)", "Asia Pacific (Sydney)", "South America (São Paulo)"};

void DrawRadioGroup(RadioGroupProps& props, dsb::Ctx& ctx) {
  const ui::RadioGroupResult result = RadioGroup("##radio", props);
  if (result.changed) {
    props.selected = result.selected;
    ctx.Action("selected", props.options[static_cast<std::size_t>(result.selected)]);
  }
}

const dsb::Component<RadioGroupProps> kRadioGroup{
    .title = "Inputs/Radio group",
    .doc = kDoc,
    .render = DrawRadioGroup,
    .stories = {
        {.name = "Vertical"},
        {.name = "Horizontal",
         .args =
             [](RadioGroupProps& p) {
               p.label = "Range";
               p.options = kRanges;
               p.selected = 1;
               p.horizontal = true;
             }},
        {.name = "Disabled",
         .args =
             [](RadioGroupProps& p) {
               p.selected = 2;
               p.disabled = true;
             }},
        {.name = "Many options",
         .doc = "Seven options are about the most a radio group should hold.",
         .args =
             [](RadioGroupProps& p) {
               p.label = "Region";
               p.options = kRegions;
               p.selected = 4;
             }},
    }};

}  // namespace
}  // namespace demo::storybook
