// Stories of demo::ui::Slider: the default, a value with a unit, a stepped range and a disabled
// slider. The render writes moves back into the props.

#include "demo/ui/Slider.h"

#include <format>
#include <string>
#include <string_view>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::Slider;
using ui::SliderProps;

constexpr std::string_view kDoc =
    R"md(A slider chooses a number in a range by dragging a thumb along a track, where the exact value
matters less than its position: volume, opacity, a delay. For exact numbers, use a text field.
The label line shows the value, with its `unit`; a `step` snaps it to round numbers.

The slider fills the width it is given. It is controlled: it shows `value` and reports moves,
and the caller stores them.

```cpp
const auto volume = demo::ui::Slider("##volume", {.value = audio.volume, .unit = "%"});
if (volume.changed) {
  audio.volume = volume.value;
}
```
)md";

void DrawSlider(SliderProps& props, dsb::Ctx& ctx) {
  const ui::SliderResult result = Slider("##slider", props);
  if (result.changed) {
    props.value = result.value;
    ctx.Action("changed", std::format("{}", result.value));
  }
}

const dsb::Component<SliderProps> kSlider{.title = "Inputs/Slider",
                                          .doc = kDoc,
                                          .render = DrawSlider,
                                          .stories =
                                              {
                                                  {.name = "Default"},
                                                  {.name = "With unit",
                                                   .args =
                                                       [](SliderProps& p) {
                                                         p.label = "Opacity";
                                                         p.value = 85.0F;
                                                         p.unit = "%";
                                                       }},
                                                  {.name = "Stepped",
                                                   .doc = "The value snaps to quarter seconds.",
                                                   .args =
                                                       [](SliderProps& p) {
                                                         p.label = "Delay";
                                                         p.value = 1.25F;
                                                         p.min = 0.0F;
                                                         p.max = 5.0F;
                                                         p.step = 0.25F;
                                                         p.unit = "s";
                                                       }},
                                                  {.name = "Disabled",
                                                   .args =
                                                       [](SliderProps& p) {
                                                         p.value = 60.0F;
                                                         p.disabled = true;
                                                       }},
                                              },
                                          .decorators = {.container_width = 280.0F}};

}  // namespace
}  // namespace demo::storybook
