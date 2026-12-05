// Stories of demo::ui::ProgressBar: empty, half and complete, an indeterminate bar that counts
// the story's seconds, and a failing upload in the danger tone.

#include "demo/ui/ProgressBar.h"

#include <format>
#include <string>
#include <string_view>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::ProgressBar;
using ui::ProgressBarProps;

constexpr std::string_view kDoc =
    R"md(A progress bar shows how much of a task is done, when that is known: an upload, an export, a
migration. The label says what is in progress and the percentage how far it is. Neutral bars
fill with the theme's accent; give a bar the **Danger** tone while the work is failing and
**Success** once it is done.

When the length of the work is not known yet, set `indeterminate`: a segment sweeps along the
track until there is a value to show. With reduced motion it stands still.

```cpp
demo::ui::ProgressBar("##upload", {.value = upload.Done(), .label = "Uploading files"});
```
)md";

void DrawBar(ProgressBarProps& props, const dsb::Ctx& /*ctx*/) {
  ProgressBar("##progress", props);
}

// Indeterminate work says how long it has been waiting: the label counts the seconds of the
// story clock, which the snapshot freezes like the sweep.
void DrawWaiting(ProgressBarProps& props, const dsb::Ctx& ctx) {
  const std::string label = std::format("Waiting for the server ({:.0f} s)", ctx.Time());
  ProgressBarProps shown = props;
  shown.label = label;
  ProgressBar("##progress", shown);
}

const dsb::Component<ProgressBarProps> kProgressBar{
    .title = "Feedback/Progress bar",
    .doc = kDoc,
    .render = DrawBar,
    .stories =
        {
            {.name = "Empty"},
            {.name = "Half", .args = [](ProgressBarProps& p) { p.value = 0.5F; }},
            {.name = "Complete",
             .args =
                 [](ProgressBarProps& p) {
                   p.value = 1.0F;
                   p.label = "Upload complete";
                   p.tone = ui::Tone::Success;
                 }},
            {.name = "Indeterminate",
             .doc = "The segment sweeps with the story clock; the label counts its seconds.",
             .args = [](ProgressBarProps& p) { p.indeterminate = true; },
             .render = DrawWaiting},
            {.name = "Danger",
             .args =
                 [](ProgressBarProps& p) {
                   p.value = 0.72F;
                   p.label = "Upload failing: retrying";
                   p.tone = ui::Tone::Danger;
                 }},
        },
    .decorators = {.container_width = 320.0F}};

}  // namespace
}  // namespace demo::storybook
