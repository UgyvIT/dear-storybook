#include "test_stories.h"

#include <format>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include <imgui.h>

#include "dsb/core/component.h"

namespace dsb::testing {
namespace {

struct LabelProps {
  std::string text = "Hello";
  int lines = 1;
};

template <class V>
void Describe(LabelProps& props, V& visitor) {
  visitor.field("text", props.text);
  visitor.field("lines", props.lines);
}

void DrawLines(const LabelProps& props) {
  for (int line = 0; line < props.lines; ++line) {
    ImGui::TextUnformatted(props.text.c_str());
  }
}

void Counter(const LabelProps& props, Ctx& ctx) {
  int* const frames = ImGui::GetStateStorage()->GetIntRef(ImGui::GetID("frames"), 0);
  ++*frames;
  ctx.Action("count", std::to_string(*frames));
  DrawLines(props);
}

void Asserting(const LabelProps& props, Ctx& /*ctx*/) {
  IM_ASSERT(props.lines <= 9 && "a label has at most 9 lines");
  DrawLines(props);
}

// An image of a texture never registered with ImGui (RegisterUserTexture), which so never gets
// an id.
void UnknownTexture(const LabelProps& /*props*/, Ctx& /*ctx*/) {
  static ImTextureData texture;  // outlives every frame that draws it
  if (texture.Pixels == nullptr) {
    texture.Create(ImTextureFormat_RGBA32, 2, 2);
  }
  ImGui::Image(texture.GetTexRef(), ImVec2(8.0F, 8.0F));
}

// A list 150 px tall of `lines` cards 60 px tall: the third is cut off by the list's bottom.
void CardList(const LabelProps& props, Ctx& /*ctx*/) {
  ImGui::BeginChild("list", ImVec2(200.0F, 150.0F));
  for (int card = 0; card < props.lines; ++card) {
    ImGui::PushID(card);
    ImGui::BeginChild("card", ImVec2(0.0F, 60.0F), ImGuiChildFlags_Borders);
    ImGui::TextUnformatted(props.text.c_str());
    ImGui::EndChild();
    ImGui::PopID();
  }
  ImGui::EndChild();
}

void Throwing(const LabelProps& props, Ctx& /*ctx*/) {
  if (props.text == "throw") {
    throw std::runtime_error("bad text");
  }
  if (props.text == "throw an int") {
    throw 42;  // NOLINT(bugprone-std-exception-baseclass): what a C library callback might throw
  }
  DrawLines(props);
}

void Tooltip(const LabelProps& props, Ctx& /*ctx*/) {
  DrawLines(props);
  ImGui::SetNextWindowPos(ImVec2(300.0F, 200.0F));
  ImGui::BeginTooltip();
  ImGui::TextUnformatted("A tooltip");
  ImGui::EndTooltip();
}

void Marked(const LabelProps& props, Ctx& ctx) {
  ImGui::Button("First");
  ctx.MarkTarget();
  ImGui::Button(props.text.c_str());
}

void Hint(const LabelProps& props, Ctx& /*ctx*/) {
  ImGui::Button(props.text.c_str());
  ImGui::SetItemTooltip("More about it");
}

// Takes on ImGui's Mac behaviour when its text is "mac", then reports the Ctrl and Super keys
// that it sees held.
void Modifiers(const LabelProps& props, Ctx& ctx) {
  ImGuiIO& io = ImGui::GetIO();
  io.ConfigMacOSXBehaviors = props.text == "mac";
  std::string held;
  for (const auto& [down, name] :
       {std::pair{io.KeyCtrl, "Ctrl "}, std::pair{io.KeySuper, "Super "},
        std::pair{ImGui::IsKeyDown(ImGuiKey_LeftCtrl), "LeftCtrl "},
        std::pair{ImGui::IsKeyDown(ImGuiKey_LeftSuper), "LeftSuper "},
        std::pair{ImGui::IsKeyDown(ImGuiKey_RightCtrl), "RightCtrl "},
        std::pair{ImGui::IsKeyDown(ImGuiKey_RightSuper), "RightSuper "}}) {
    if (down) {
      held += name;
    }
  }
  ctx.Action("held", held);
}

// A button that reports how long it has been held down, rounded to whole seconds (frame times
// summed may fall a hair short of the whole second they make); -1 when it is not.
void PressTimer(const LabelProps& props, Ctx& ctx) {
  ImGui::Button(props.text.c_str());
  const float held = ImGui::IsItemActive() ? ImGui::GetIO().MouseDownDuration[0] : -1.0F;
  ctx.Action("held", std::format("{:.0f}", held));
}

// Times itself from its first frame on ImGui's clock, as a fade-in does, and reports the seconds
// since then, rounded to whole ones.
void FadeIn(const LabelProps& props, Ctx& ctx) {
  ImGuiStorage& storage = *ImGui::GetStateStorage();
  const ImGuiID start = ImGui::GetID("##fade-in-start");
  const auto now = static_cast<float>(ImGui::GetTime());
  const float shown = now - storage.GetFloat(start, now);
  storage.SetFloat(start, now - shown);
  DrawLines(props);
  ctx.Action("shown", std::format("{:.0f}", shown));
}

// A custom draw callback: the software renderer cannot run it and counts it as skipped.
void CustomDraw(const ImDrawList* /*list*/, const ImDrawCmd* /*command*/) {}

void HoveredButton(const LabelProps& props, Ctx& ctx) {
  ImGui::Button(props.text.c_str());
  ctx.MarkTarget();
  ctx.Action("forced", FormatForcedState(ctx.Forced()));
}

void RegisterStories() {
  const Component<LabelProps> label{
      .title = "Test/Label",
      .render = [](LabelProps& props, Ctx& /*ctx*/) { DrawLines(props); },
      .stories = {
          {.name = "Default"},
          {.name = "Button",
           .render =
               [](LabelProps& props, Ctx& ctx) {
                 if (ImGui::Button(props.text.c_str())) {
                   ctx.Action("clicked");
                 }
               }},
          {.name = "Hovered", .render = HoveredButton, .forced = {.hover = true}},
          {.name = "Reporter",
           .render =
               [](LabelProps& props, Ctx& ctx) {
                 ctx.Log(LogLevel::kInfo, "rendered");
                 ctx.Action("rendered", props.text);
                 DrawLines(props);
               }},
          {.name = "Counter", .render = Counter},
          {.name = "Asserting", .render = Asserting},
          {.name = "Unknown texture", .render = UnknownTexture},
          {.name = "Card list", .render = CardList},
          {.name = "Throwing", .render = Throwing},
          {.name = "Unbalanced",
           .render =
               [](LabelProps& props, Ctx& /*ctx*/) {
                 ImGui::PushID("never popped");
                 DrawLines(props);
               }},
          {.name = "Tooltip", .render = Tooltip},
          {.name = "Marked", .render = Marked},
          {.name = "Hint", .render = Hint},
          {.name = "Modifiers", .render = Modifiers},
          {.name = "Press timer", .render = PressTimer},
          {.name = "Fade in", .render = FadeIn},
          {.name = "Callback",
           .render =
               [](LabelProps& props, Ctx& /*ctx*/) {
                 DrawLines(props);
                 ImGui::GetWindowDrawList()->AddCallback(&CustomDraw, nullptr);
               }},
          {.name = "Forced",
           .render =
               [](LabelProps& /*props*/, Ctx& ctx) {
                 ctx.Action("forced", FormatForcedState(ctx.Forced()));
                 ImGui::TextUnformatted("Forced");
               }},
      }};
  const Component<LabelProps> card{
      .title = "Test/Card",
      .render = [](LabelProps& props, Ctx& /*ctx*/) { DrawLines(props); },
      .decorators = {.background = "sunken", .container_width = 240.0F}};
}

}  // namespace

TestStories::TestStories() {
  const ScopedRegistrationTarget target(registry_);
  RegisterStories();
  if (!registry_.RegistrationErrors().empty()) {
    throw std::logic_error(registry_.RegistrationErrors().front().message);
  }
}

const StoryEntry& TestStories::Story(std::string_view id) const {
  const StoryEntry* story = registry_.FindStory(id);
  if (story == nullptr) {
    throw std::out_of_range("no story " + std::string(id));
  }
  return *story;
}

std::unique_ptr<harness::StorySession> TestStories::Session(
    std::string_view id, const harness::SessionConfig& config) const {
  Expected<std::unique_ptr<harness::StorySession>> session =
      harness::StorySession::Create(Story(id), config);
  if (!session) {
    throw std::runtime_error(session.error().message);
  }
  return std::move(session).value();
}

std::string LastActionPayload(const harness::StorySession& session) {
  const auto& entries = session.Actions().Entries();
  return entries.empty() ? std::string("<no action>") : entries.back().payload;
}

}  // namespace dsb::testing
