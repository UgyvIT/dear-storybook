#include "panels/docs_sections.h"

#include <algorithm>
#include <cmath>
#include <string>

#include <imgui.h>

#include "dsb/assets/icons_lucide.h"
#include "dsb/base/strings.h"

#include "widgets/button.h"
#include "widgets/scopes.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

constexpr float kSectionGap = 46.0F;  // above a section's heading
constexpr float kHeadingGap = 16.0F;  // below it, before the section's content
constexpr float kPathGap = 5.0F;      // between the title and the path

float HeadingHeight(const Tokens& tokens) {
  const FontScope font(tokens.fonts.semibold, prose_size::kHeading2);
  return ImGui::GetTextLineHeight();
}

}  // namespace

void DocsGap(const Tokens& tokens, float unscaled) {
  // The item spacing comes after the last item and again after this one, so a gap is never
  // smaller than two of them.
  const float spacing = ImGui::GetStyle().ItemSpacing.y;
  ImGui::Dummy(ImVec2(0.0F, std::max(0.0F, tokens.Px(unscaled) - (2.0F * spacing))));
}

void DocsTitle(const Tokens& tokens, const services::StoryInfo& info) {
  const services::ComponentSummary& component = info.component;
  Heading(tokens, component.name.empty() ? component.title : component.name, 1);
  DocsGap(tokens, kPathGap);
  WrappedText(tokens, ReplaceAll(info.path, "/", " / "), TextTone::kMuted);
}

void DocsSection(const Tokens& tokens, std::string_view title) {
  DocsGap(tokens, kSectionGap);
  Heading(tokens, title, 2);
  DocsGap(tokens, kHeadingGap);
}

bool DocsSectionWithCopy(const Tokens& tokens, std::string_view title, bool copied, float width) {
  DocsGap(tokens, kSectionGap);
  const char32_t icon = copied ? icons::kCheck : icons::kCopy;
  const std::string word = copied ? "Copied" : "Copy";
  // The heading and the button share a line, centred on each other.
  const float left = ImGui::GetCursorPosX();
  const float top = ImGui::GetCursorPosY();
  const float heading = HeadingHeight(tokens);
  const float button = ImGui::GetFrameHeight();
  const float line = std::max(heading, button);
  ImGui::SetCursorPosY(top + std::round((line - heading) * 0.5F));
  Heading(tokens, title, 2);
  ImGui::SameLine();
  ImGui::SetCursorPos(ImVec2(left + width - ButtonWidth(tokens, word, ButtonKind::kGhost, icon),
                             top + std::round((line - button) * 0.5F)));
  // "###" keeps the button's id while its word changes.
  const bool clicked = Button(tokens, word + "###copy", ButtonKind::kGhost, icon);
  // Measured from the bottom of the line, which may lie below the centred button's.
  DocsGap(tokens, kHeadingGap + ((line - button) * 0.5F / tokens.scale));
  return clicked;
}

}  // namespace dsb::app_ui
