// Stories of demo::ui::Card: the default, an elevated card, one with footer buttons, and a
// narrow card whose body wraps more.

#include "demo/ui/Card.h"

#include <string_view>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::Card;
using ui::CardProps;

constexpr std::string_view kDoc =
    R"md(A card groups what belongs to one subject (a report, a project, a person) into a bordered
box: a title, a line of context under it, and a body that wraps to the card's width. Cards sit
side by side in grids, so keep their bodies short and their widths equal.

A **footer** adds up to two buttons at the bottom right, the primary at the end. **Elevated**
cards float above the surface on a raised fill with a shadow: use them for what lies over other
content, not for every card on a page.

```cpp
const auto card = demo::ui::Card("##report", {.footer = demo::ui::CardFooter{}});
if (card.primaryClicked) {
  OpenReport();
}
```
)md";

void DrawCard(CardProps& props, dsb::Ctx& ctx) {
  const ui::CardResult result = Card("##card", props);
  if (result.primaryClicked) {
    ctx.Action("primary", props.footer ? props.footer->primaryLabel : std::string_view{});
  }
  if (result.secondaryClicked) {
    ctx.Action("secondary", props.footer ? props.footer->secondaryLabel : std::string_view{});
  }
}

const dsb::Component<CardProps> kCard{
    .title = "Layout/Card",
    .doc = kDoc,
    .render = DrawCard,
    .stories = {
        {.name = "Default"},
        {.name = "Elevated", .args = [](CardProps& p) { p.elevated = true; }},
        {.name = "With footer", .args = [](CardProps& p) { p.footer = ui::CardFooter{}; }},
        {.name = "Narrow",
         .doc = "At 200 px the body wraps to more lines and the card grows to fit them.",
         .args = [](CardProps& p) { p.width = 200.0F; }},
    }};

}  // namespace
}  // namespace demo::storybook
