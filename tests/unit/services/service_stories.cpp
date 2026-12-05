#include "service_stories.h"

#include <stdexcept>

#include "dsb/core/component.h"

#include "support/sample_components.h"

namespace dsb::services::testing {
namespace {

void RegisterStories() {
  const Component<sample::BadgeProps> badge{
      .title = "Display/Status badge",
      .doc = "Shows the state of an order.",
      .function = "StatusBadge",
      .render = [](sample::BadgeProps& /*props*/, Ctx& /*ctx*/) {},
      .stories = {
          {.name = "Default"},
          {.name = "Warning",
           .args =
               [](sample::BadgeProps& props) {
                 props.tone = sample::Tone::Warning;
                 props.text = "Waiting for truck";
               }},
          {.name = "Long text",
           .doc = "Wraps at maxWidth.",
           .args =
               [](sample::BadgeProps& props) {
                 props.text = "Waiting for the truck from the northern warehouse";
                 props.maxWidth = 120.0F;
               },
           .render = [](sample::BadgeProps& /*props*/, Ctx& /*ctx*/) {},
           .play = [](Play& /*play*/) {},
           .modes = {"dark", "light,compact"},
           .budget = {.max_vertices = 2000},
           .snapshot = {.threshold = 0.2}},
      }};
  const Component<sample::CardProps> card{
      .title = "Layout/Card",
      .doc = "A framed group.",
      .render = [](sample::CardProps& /*props*/, Ctx& /*ctx*/) {},
  };
}

}  // namespace

ServiceStories::ServiceStories() {
  const ScopedRegistrationTarget target(registry_);
  RegisterStories();
  if (!registry_.RegistrationErrors().empty()) {
    throw std::logic_error(registry_.RegistrationErrors().front().message);
  }
}

}  // namespace dsb::services::testing
