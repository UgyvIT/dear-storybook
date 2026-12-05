// Stories of consumer::Greeting.

#include "greeting.h"

#include "dsb/dsb.h"

namespace {

void DrawGreeting(consumer::GreetingProps& props, dsb::Ctx& ctx) {
  if (consumer::Greeting(props)) {
    ctx.Action("wave", props.name);
  }
}

const dsb::Component<consumer::GreetingProps> kGreeting{
    .title = "Example/Greeting",
    .render = DrawGreeting,
    .stories = {
        {.name = "Default"},
        {.name = "Loud", .args = [](consumer::GreetingProps& p) { p.loud = true; }},
    }};

}  // namespace
