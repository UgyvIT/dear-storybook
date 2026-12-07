#include "panels/save_story_dialog.h"

#include <algorithm>
#include <cfloat>
#include <format>
#include <string>
#include <string_view>
#include <utility>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include "dsb/assets/icons_lucide.h"
#include "dsb/describe/json_codec.h"

#include "theme/color.h"
#include "widgets/button.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr const char* kPopupId = "Save as story";
constexpr float kCodeWidth = 460.0F;
constexpr float kCodeHeight = 160.0F;
constexpr float kPadding = 16.0F;
constexpr float kMargin = 12.0F;  // kept free around the dialog on a small window
constexpr std::string_view kAppend = "Append to file";
constexpr std::string_view kCopy = "Copy code";
constexpr std::string_view kCancel = "Cancel";

// How wide the fields are: kCodeWidth, or what a narrow window leaves of it.
float FieldWidth(const Tokens& tokens) {
  const float room = ImGui::GetMainViewport()->WorkSize.x - (2.0F * tokens.Px(kMargin + kPadding));
  return std::clamp(room, 1.0F, tokens.Px(kCodeWidth));
}

// Keeps the next button of a row on the line when it fits in `width` after the `line` pixels
// already used; starts a new line otherwise.
void FlowButton(float button, float width, float& line) {
  const float gap = ImGui::GetStyle().ItemSpacing.x;
  if (line > 0.0F && line + gap + button <= width) {
    ImGui::SameLine();
    line += gap + button;
  } else {
    line = button;
  }
}

}  // namespace

void SaveStoryDialog::Open(std::string story_id, Json args) {
  story_ = std::move(story_id);
  args_ = std::move(args);
  name_.clear();
  preview_.reset();
  error_.reset();
  open_requested_ = true;
}

void SaveStoryDialog::Draw(const Tokens& tokens, const services::WorkbenchService& service) {
  if (open_requested_) {
    ImGui::OpenPopup(kPopupId);
    open_requested_ = false;
  }
  // In the middle of the window, which it never outgrows: on a phone, the window shrinks when
  // the on-screen keyboard opens, and the dialog follows.
  const ImGuiViewport& viewport = *ImGui::GetMainViewport();
  ImGui::SetNextWindowPos(viewport.GetCenter(), ImGuiCond_Always, ImVec2(0.5F, 0.5F));
  ImGui::SetNextWindowSizeConstraints(
      ImVec2(0.0F, 0.0F), ImVec2(FLT_MAX, viewport.WorkSize.y - (2.0F * tokens.Px(kMargin))));
  const StyleScope padding(ImGuiStyleVar_WindowPadding,
                           ImVec2(tokens.Px(kPadding), tokens.Px(kPadding)));
  if (!ImGui::BeginPopupModal(kPopupId, nullptr,
                              ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {
    return;
  }
  const float width = FieldWidth(tokens);
  WrappedText(tokens, "Saves the current args as a new story of the same component.");
  if (ImGui::IsWindowAppearing()) {
    ImGui::SetKeyboardFocusHere();
  }
  ImGui::SetNextItemWidth(width);
  if (ImGui::InputTextWithHint("##name", "Story name, such as Waiting again", &name_)) {
    Refresh(service);
  }
  DrawPreview(tokens, width);
  DrawButtons(tokens, service, width);
  ImGui::EndPopup();
}

// The args are the props' own values, read-only ones included: a list the controls shortened
// brings later elements' read-only members to earlier indices.
services::SaveStoryParams SaveStoryDialog::Params(bool apply) const {
  return {.story = story_,
          .name = name_,
          .args = args_,
          .read_only = describe::ReadOnly::kSet,
          .apply = apply};
}

void SaveStoryDialog::Refresh(const services::WorkbenchService& service) {
  preview_.reset();
  error_.reset();
  if (name_.empty()) {
    return;
  }
  Expected<services::SaveStoryResult> result = service.SaveStory(Params(false));
  if (result) {
    preview_ = std::move(result).value();
  } else {
    error_ = std::move(result).error();
  }
}

void SaveStoryDialog::DrawPreview(const Tokens& tokens, float width) const {
  if (error_) {
    WrappedText(tokens, error_->message, TextTone::kDanger);
    return;
  }
  std::string code = preview_ ? preview_->code : std::string("// Name the story to see its code.");
  {
    const FontScope mono(tokens.fonts.mono, type_size::kMono);
    const ColorScope sunken(ImGuiCol_FrameBg, tokens.colors->bg_sunken);
    // Wrapped: a field that does not have the keyboard never scrolls sideways, so the end of a
    // long line would stay out of sight (on a phone, for good). Copy code copies the lines whole.
    ImGui::InputTextMultiline("##code", &code, ImVec2(width, tokens.Px(kCodeHeight)),
                              ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_WordWrap);
  }
  if (!preview_) {
    return;
  }
  if (!preview_->file.empty()) {
    Text(tokens, preview_->file.filename().string(), TextTone::kMuted);
  }
  if (!preview_->can_apply) {
    WrappedText(tokens, preview_->blocked_reason, TextTone::kWarning);
  }
}

void SaveStoryDialog::DrawButtons(const Tokens& tokens, const services::WorkbenchService& service,
                                  float width) {
  // One row when it fits; on a narrow window, as many rows as it takes.
  float line = 0.0F;
  {
    const DisabledScope disabled(!preview_ || !preview_->can_apply);
    FlowButton(ButtonWidth(tokens, kAppend, ButtonKind::kPrimary), width, line);
    if (Button(tokens, kAppend, ButtonKind::kPrimary)) {
      Append(service);
    }
  }
  {
    const DisabledScope disabled(!preview_);
    FlowButton(ButtonWidth(tokens, kCopy, ButtonKind::kSecondary, icons::kCopy), width, line);
    if (Button(tokens, kCopy, ButtonKind::kSecondary, icons::kCopy) && preview_) {
      ImGui::SetClipboardText(preview_->code.c_str());
    }
  }
  FlowButton(ButtonWidth(tokens, kCancel, ButtonKind::kGhost), width, line);
  if (Button(tokens, kCancel, ButtonKind::kGhost) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
    ImGui::CloseCurrentPopup();
  }
}

void SaveStoryDialog::Append(const services::WorkbenchService& service) {
  const Expected<services::SaveStoryResult> result = service.SaveStory(Params(true));
  if (!result) {
    error_ = result.error();
    return;
  }
  last_saved_ = std::format("Saved '{}' to {}. Rebuild the storybook to see it.", result->name,
                            result->file.filename().string());
  saved_from_ = story_;
  ImGui::CloseCurrentPopup();
}

}  // namespace dsb::app_ui
