#include "panels/save_story_dialog.h"

#include <format>
#include <utility>

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include "dsb/assets/icons_lucide.h"

#include "theme/color.h"
#include "widgets/button.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr const char* kPopupId = "Save as story";
constexpr float kCodeWidth = 460.0F;
constexpr float kCodeHeight = 160.0F;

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
  const StyleScope padding(ImGuiStyleVar_WindowPadding, ImVec2(tokens.Px(16.0F), tokens.Px(16.0F)));
  if (!ImGui::BeginPopupModal(kPopupId, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
    return;
  }
  WrappedText(tokens, "Saves the current args as a new story of the same component.");
  if (ImGui::IsWindowAppearing()) {
    ImGui::SetKeyboardFocusHere();
  }
  ImGui::SetNextItemWidth(tokens.Px(kCodeWidth));
  if (ImGui::InputTextWithHint("##name", "Story name, such as Waiting again", &name_)) {
    Refresh(service);
  }
  DrawPreview(tokens);
  DrawButtons(tokens, service);
  ImGui::EndPopup();
}

void SaveStoryDialog::Refresh(const services::WorkbenchService& service) {
  preview_.reset();
  error_.reset();
  if (name_.empty()) {
    return;
  }
  Expected<services::SaveStoryResult> result =
      service.SaveStory({.story = story_, .name = name_, .args = args_, .apply = false});
  if (result) {
    preview_ = std::move(result).value();
  } else {
    error_ = std::move(result).error();
  }
}

void SaveStoryDialog::DrawPreview(const Tokens& tokens) const {
  if (error_) {
    WrappedText(tokens, error_->message, TextTone::kDanger);
    return;
  }
  std::string code = preview_ ? preview_->code : std::string("// Name the story to see its code.");
  {
    const FontScope mono(tokens.fonts.mono, type_size::kMono);
    const ColorScope sunken(ImGuiCol_FrameBg, tokens.colors->bg_sunken);
    ImGui::InputTextMultiline("##code", &code,
                              ImVec2(tokens.Px(kCodeWidth), tokens.Px(kCodeHeight)),
                              ImGuiInputTextFlags_ReadOnly);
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

void SaveStoryDialog::DrawButtons(const Tokens& tokens, const services::WorkbenchService& service) {
  {
    const DisabledScope disabled(!preview_ || !preview_->can_apply);
    if (Button(tokens, "Append to file", ButtonKind::kPrimary)) {
      Append(service);
    }
  }
  ImGui::SameLine();
  {
    const DisabledScope disabled(!preview_);
    if (Button(tokens, "Copy code", ButtonKind::kSecondary, icons::kCopy) && preview_) {
      ImGui::SetClipboardText(preview_->code.c_str());
    }
  }
  ImGui::SameLine();
  if (Button(tokens, "Cancel", ButtonKind::kGhost) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
    ImGui::CloseCurrentPopup();
  }
}

void SaveStoryDialog::Append(const services::WorkbenchService& service) {
  const Expected<services::SaveStoryResult> result =
      service.SaveStory({.story = story_, .name = name_, .args = args_, .apply = true});
  if (!result) {
    error_ = result.error();
    return;
  }
  last_saved_ = std::format("Saved '{}' to {}. Rebuild the storybook to see it.", result->name,
                            result->file.filename().string());
  ImGui::CloseCurrentPopup();
}

}  // namespace dsb::app_ui
