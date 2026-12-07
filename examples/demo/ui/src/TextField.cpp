#include "demo/ui/TextField.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <unordered_map>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include "Draw.h"
#include "Field.h"
#include "demo/ui/Theme.h"

namespace demo::ui {
namespace {

// The edit buffer of each field id, which the result's value views. A program has a handful,
// so they are kept for its lifetime; thread_local keeps fields drawn on different threads
// apart.
std::string& BufferFor(ImGuiID id) {
  thread_local std::unordered_map<ImGuiID, std::string> buffers;
  return buffers[id];
}

bool IsContinuationByte(char byte) {
  return (static_cast<unsigned char>(byte) & 0xC0U) == 0x80U;
}

// Characters, not bytes: UTF-8 continuation bytes are not counted.
int CountCharacters(std::string_view text) {
  return static_cast<int>(
      std::ranges::count_if(text, [](char b) { return !IsContinuationByte(b); }));
}

// The most characters an edit may leave: maxLength, or the length before the edit when a value
// given longer already had more, which an edit may shorten but not lengthen (as in HTML).
struct LengthLimit {
  int maxLength = 0;
  int before = 0;
};

// Enforces the limit by deleting the newest characters, just before the cursor, so a paste
// that does not fit is cut rather than refused.
int LimitLength(ImGuiInputTextCallbackData* data) {
  if (data->EventFlag != ImGuiInputTextFlags_CallbackEdit) {
    return 0;
  }
  const auto& limit = *static_cast<const LengthLimit*>(data->UserData);
  int excess =
      CountCharacters(std::string_view(data->Buf, static_cast<std::size_t>(data->BufTextLen)))
      - std::max(limit.maxLength, limit.before);
  int start = data->CursorPos;
  while (excess > 0 && start > 0) {
    --start;
    if (!IsContinuationByte(data->Buf[start])) {
      --excess;
    }
  }
  data->DeleteChars(start, data->CursorPos - start);
  return 0;
}

// ImGui flags are plain ints; combining them unsigned keeps the bitwise operations defined.
ImGuiInputTextFlags FlagsFor(const TextFieldProps& props) {
  unsigned flags = 0U;
  if (props.password) {
    flags |= static_cast<unsigned>(ImGuiInputTextFlags_Password);
  }
  if (props.maxLength > 0) {
    flags |= static_cast<unsigned>(ImGuiInputTextFlags_CallbackEdit);
  }
  return static_cast<ImGuiInputTextFlags>(flags);
}

struct EditOutcome {
  bool changed = false;
  bool hovered = false;
  bool active = false;
};

// Dear ImGui's single-line editor with a transparent frame the height of a medium control,
// over a field box that is drawn behind it once the editor's state is known.
EditOutcome EditBox(std::string& buffer, const TextFieldProps& props, float width,
                    float spacing_below) {
  const Theme& theme = CurrentTheme();
  const ControlMetrics& control = theme.metrics.ForSize(Size::Medium);
  ImDrawList& list = *ImGui::GetWindowDrawList();
  list.ChannelsSplit(2);
  list.ChannelsSetCurrent(1);
  EditOutcome outcome;
  {
    const detail::ScopedFont font(theme.fonts.regular, control.fontSize);
    const float padding_y = std::floor((control.height - ImGui::GetFontSize()) * 0.5F);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(std::round(control.paddingX * 0.75F), padding_y));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0F);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                        ImVec2(ImGui::GetStyle().ItemSpacing.x, spacing_below));
    for (const ImGuiCol frame :
         {ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered, ImGuiCol_FrameBgActive}) {
      ImGui::PushStyleColor(frame, 0U);
    }
    const std::string hint(props.placeholder);  // Dear ImGui wants it NUL-terminated
    LengthLimit limit{.maxLength = props.maxLength, .before = CountCharacters(buffer)};
    ImGui::SetNextItemWidth(width);
    outcome.changed = ImGui::InputTextWithHint("##input", hint.c_str(), &buffer, FlagsFor(props),
                                               LimitLength, &limit);
    outcome.hovered = ImGui::IsItemHovered();
    outcome.active = ImGui::IsItemActive();
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar(3);
  }
  list.ChannelsSetCurrent(0);
  detail::DrawFieldBox(
      list, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(),
      {.hovered = outcome.hovered, .active = outcome.active, .invalid = !props.error.empty()});
  list.ChannelsMerge();
  if (outcome.hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_TextInput);
  }
  return outcome;
}

}  // namespace

TextFieldResult TextField(const char* id, const TextFieldProps& props) {
  const Theme& theme = CurrentTheme();
  ImGui::PushID(id);
  std::string& buffer = BufferFor(ImGui::GetID("##input"));
  // The value may view this very buffer, when the caller stored the last result: compare first.
  if (std::string_view(buffer) != props.value) {
    buffer.assign(props.value);
  }
  ImGui::BeginDisabled(props.disabled);
  ImGui::BeginGroup();
  detail::FieldLabel(props.label);
  const float width = detail::FieldWidth(props.width);
  const bool has_note = !props.helper.empty() || !props.error.empty() || props.maxLength > 0;
  const float spacing_below =
      has_note ? theme.metrics.field.helperGap : ImGui::GetStyle().ItemSpacing.y;
  const EditOutcome edit = EditBox(buffer, props, width, spacing_below);
  if (has_note) {
    const std::string counter =
        props.maxLength > 0 ? std::format("{} / {}", CountCharacters(buffer), props.maxLength)
                            : std::string();
    detail::FieldNoteLine({.helper = props.helper, .error = props.error, .counter = counter},
                          width);
  }
  ImGui::EndGroup();
  ImGui::EndDisabled();
  ImGui::PopID();
  return {.changed = edit.changed, .value = buffer, .active = edit.active};
}

}  // namespace demo::ui
