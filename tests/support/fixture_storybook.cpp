#include "support/fixture_storybook.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>

#include <imgui.h>

#include "dsb/core/component.h"

#include "support/sample_components.h"

namespace dsb::testing {
namespace {

void DrawBadge(const sample::BadgeProps& props) {
  // Observable only over the picture, and no pixel of it: tests of the workbench that hover the
  // picture see the hand cursor, so one that checks the cursor elsewhere moves the pointer off.
  ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  const std::string text(props.text);
  ImGui::TextUnformatted(text.c_str());
}

// Logs a warning and reports an action every frame, so renders have both to pass on.
void DrawReportingBadge(const sample::BadgeProps& props, Ctx& ctx) {
  if (props.maxWidth > 0.0F) {
    ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + props.maxWidth);
  }
  DrawBadge(props);
  if (props.maxWidth > 0.0F) {
    ImGui::PopTextWrapPos();
  }
  ctx.Log(LogLevel::kWarn, "text wraps");
  ctx.Action("measured", std::to_string(props.count));
}

void DrawCard(const sample::CardProps& props, const Ctx& ctx) {
  if (ctx.CurrentMode().scale_percent == 200) {
    throw std::runtime_error("cards are not drawn at 200%");
  }
  const std::string title(props.title);
  ImGui::TextUnformatted(title.c_str());
  ImGui::Button(std::string(props.footer.primaryLabel).c_str());
}

void RegisterStories() {
  const Component<sample::BadgeProps> badge{
      .title = "Display/Status badge",
      .doc = "Shows the state of an order.",
      .function = "StatusBadge",
      .render = [](sample::BadgeProps& props, Ctx& /*ctx*/) { DrawBadge(props); },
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
           .render = DrawReportingBadge,
           .play = [](Play& /*play*/) {},
           .modes = {"dark", "light,compact"},
           .budget = {.max_vertices = 2000},
           .snapshot = {.threshold = 0.2}},
      }};
  const Component<sample::CardProps> card{
      .title = "Layout/Card",
      .doc = "A framed group.",
      .render = [](sample::CardProps& props, Ctx& ctx) { DrawCard(props, ctx); },
  };
}

}  // namespace

FixtureStorybook::FixtureStorybook() {
  const ScopedRegistrationTarget target(registry_);
  RegisterStories();
  if (!registry_.RegistrationErrors().empty()) {
    throw std::logic_error(registry_.RegistrationErrors().front().message);
  }
}

FixtureStorybook::FixtureStorybook(const std::filesystem::path& story_file) {
  const FixtureStorybook recorded;
  for (const ComponentEntry* component : recorded.Get().Components()) {
    ComponentEntry copy = *component;
    copy.source_file = story_file.string();
    if (Expected<void> added = registry_.Add(std::move(copy)); !added) {
      throw std::logic_error(added.error().message);
    }
  }
}

}  // namespace dsb::testing
