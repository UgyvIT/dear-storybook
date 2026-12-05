// Stories of demo::ui::Alert: one per tone, a dismissible alert with an action, and a long
// message that wraps.

#include "demo/ui/Alert.h"

#include <string_view>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::Alert;
using ui::AlertProps;
using ui::Tone;

constexpr std::string_view kDoc =
    R"md(An alert is a message that stays in the layout until its cause is resolved or the user
dismisses it: an available update, a sync problem, a trial that ends soon. The tone colours the
box and picks the icon, and the title says the same in words.

Keep the title to a few words and put the details and the next step in the message, which
wraps. A **dismissible** alert reports the close button; the caller stops drawing it. An
`actionLabel` adds a small button for the obvious next step.

```cpp
if (showUpdate) {
  const auto alert = demo::ui::Alert("##update", {.dismissible = true, .actionLabel = "Update"});
  showUpdate = !alert.dismissed;
}
```
)md";

void DrawAlert(AlertProps& props, dsb::Ctx& ctx) {
  const ui::AlertResult result = Alert("##alert", props);
  if (result.dismissed) {
    ctx.Action("dismissed", props.title);
  }
  if (result.actionClicked) {
    ctx.Action("action", props.actionLabel);
  }
}

const dsb::Component<AlertProps> kAlert{
    .title = "Feedback/Alert",
    .doc = kDoc,
    .render = DrawAlert,
    .stories =
        {
            {.name = "Info"},
            {.name = "Success",
             .args =
                 [](AlertProps& p) {
                   p.tone = Tone::Success;
                   p.title = "Payment received";
                   p.message = "We have sent the receipt to billing@northwind.example.";
                 }},
            {.name = "Warning",
             .args =
                 [](AlertProps& p) {
                   p.tone = Tone::Warning;
                   p.title = "Trial ends in 3 days";
                   p.message = "Choose a plan to keep your projects and their history.";
                 }},
            {.name = "Danger",
             .args =
                 [](AlertProps& p) {
                   p.tone = Tone::Danger;
                   p.title = "Sync failed";
                   p.message = "Changes since 14:02 are only on this device.";
                 }},
            {.name = "Dismissible with action",
             .args =
                 [](AlertProps& p) {
                   p.dismissible = true;
                   p.actionLabel = "Update now";
                 }},
            {.name = "Long message wraps",
             .args =
                 [](AlertProps& p) {
                   p.tone = Tone::Warning;
                   p.title = "Scheduled maintenance";
                   p.message =
                       "On Saturday between 02:00 and 04:00 UTC the service is read-only while we "
                       "move it to new servers. Edits made during that time are rejected, so "
                       "finish "
                       "or save your work before it starts.";
                   p.dismissible = true;
                 }},
        },
    .decorators = {.container_width = 420.0F}};

}  // namespace
}  // namespace demo::storybook
