#include "snapshot_stories.h"

#include <stdexcept>
#include <string>

#include <imgui.h>

#include "dsb/core/component.h"

namespace dsb::testing {
namespace {

struct SnapProps {
  std::string text = "Snap";
  int lines = 1;
};

template <class V>
void Describe(SnapProps& props, V& visitor) {
  visitor.field("text", props.text);
  visitor.field("lines", props.lines);
}

void DrawLines(const SnapProps& props) {
  for (int line = 0; line < props.lines; ++line) {
    ImGui::TextUnformatted(props.text.c_str());
  }
}

void Warning(const SnapProps& props, Ctx& ctx) {
  ctx.Log(LogLevel::kWarn, "careful");
  DrawLines(props);
}

void Unbalanced(const SnapProps& props, Ctx& /*ctx*/) {
  ImGui::PushID("never popped");
  DrawLines(props);
}

[[noreturn]] void Throwing(SnapProps& /*props*/, Ctx& /*ctx*/) {
  throw std::runtime_error("broken");
}

void RegisterStories() {
  const Component<SnapProps> badge{
      .title = "Snap/Badge",
      .render = [](SnapProps& props, Ctx& /*ctx*/) { ImGui::Button(props.text.c_str()); }};
  const Component<SnapProps> label{
      .title = "Snap/Label",
      .render = [](SnapProps& props, Ctx& /*ctx*/) { DrawLines(props); },
      .stories = {
          {.name = "Default"},
          {.name = "Warning", .render = Warning},
          {.name = "Unbalanced", .render = Unbalanced},
          {.name = "Throwing", .render = Throwing},
          {.name = "Blank", .render = [](SnapProps& /*props*/, Ctx& /*ctx*/) {}},
          {.name = "Skipped", .snapshot = {.skip = true, .skip_reason = "Animated"}},
          {.name = "Tolerant", .snapshot = {.max_diff_pixels = 40}},
          {.name = "Themed", .modes = {"light"}},
          {.name = "Misconfigured", .modes = {"sepia"}},
      }};
}

}  // namespace

SnapshotStories::SnapshotStories() {
  const ScopedRegistrationTarget target(registry_);
  RegisterStories();
  if (!registry_.RegistrationErrors().empty()) {
    throw std::logic_error(registry_.RegistrationErrors().front().message);
  }
}

const StoryEntry& SnapshotStories::Story(std::string_view id) const {
  const StoryEntry* story = registry_.FindStory(id);
  if (story == nullptr) {
    throw std::out_of_range("no story " + std::string(id));
  }
  return *story;
}

}  // namespace dsb::testing
