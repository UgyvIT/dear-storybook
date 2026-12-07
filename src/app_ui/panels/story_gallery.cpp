#include "panels/story_gallery.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>

#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/assets/icons.h"
#include "dsb/assets/icons_lucide.h"

#include "theme/color.h"
#include "widgets/scopes.h"
#include "widgets/tooltip.h"

namespace dsb::app_ui {
namespace {

constexpr float kCardMinWidth = 216.0F;
constexpr float kCardGap = 16.0F;
constexpr float kWellInset = 8.0F;     // around the thumbnail's well, inside the card
constexpr float kWellHeight = 124.0F;  // the thumbnail's well
constexpr float kPicturePad = 10.0F;   // around the picture, inside the well
constexpr float kNameHeight = 44.0F;   // the name's strip under the well
constexpr float kNamePadding = 13.0F;  // left and right of the name
constexpr float kThumbnailSide = 320.0F;

const ImVec4& CardFill(const Palette& p, bool current, bool hovered) {
  if (current) {
    return p.bg_selected;
  }
  return hovered ? p.bg_hover : p.bg_raised;
}

// The picture fitted into the well, centred, never enlarged beyond the display's scale (a
// small component stays crisp); a muted icon while it renders or when it failed.
void Picture(const Tokens& t, ThumbnailCache::Thumbnail thumbnail, ImVec2 min, ImVec2 max) {
  ImDrawList& list = *ImGui::GetWindowDrawList();
  const ImVec2 centre((min.x + max.x) * 0.5F, (min.y + max.y) * 0.5F);
  if (thumbnail.texture == nullptr) {
    const char32_t icon =
        thumbnail.state == ThumbnailCache::State::kFailed ? icons::kImageOff : icons::kImage;
    const std::string glyph = assets::IconUtf8(icon);
    const FontScope font(t.fonts.regular, type_size::kIcon);
    const ImVec2 size = ImGui::CalcTextSize(glyph.c_str());
    list.AddText(
        ImVec2(std::round(centre.x - (size.x * 0.5F)), std::round(centre.y - (size.y * 0.5F))),
        ToU32(t.colors->text_muted), glyph.c_str());
    return;
  }
  const ImVec2 image = thumbnail.texture->Size();
  const float pad = t.Px(kPicturePad);
  const float scale = std::min({(max.x - min.x - (2.0F * pad)) / image.x,
                                (max.y - min.y - (2.0F * pad)) / image.y, t.scale});
  const ImVec2 size(std::round(image.x * scale), std::round(image.y * scale));
  const ImVec2 top_left(std::round(centre.x - (size.x * 0.5F)),
                        std::round(centre.y - (size.y * 0.5F)));
  list.AddImage(thumbnail.texture->Ref(), top_left,
                ImVec2(top_left.x + size.x, top_left.y + size.y));
}

void Name(const Tokens& t, const GalleryStory& story, bool current, ImVec2 min, ImVec2 max) {
  const FontScope font(current ? t.fonts.semibold : t.fonts.regular, prose_size::kSmall);
  const ColorScope color(ImGuiCol_Text,
                         current ? t.colors->text_primary : t.colors->text_secondary);
  const float top = std::round(min.y + ((max.y - min.y - ImGui::GetFontSize()) * 0.5F));
  const ImVec2 text_min(min.x + t.Px(kNamePadding), top);
  const ImVec2 text_max(max.x - t.Px(kNamePadding), top + ImGui::GetFontSize());
  ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), text_min, text_max, text_max.x,
                            story.name.c_str(), story.name.c_str() + story.name.size(), nullptr);
}

// One card; returns whether it was clicked.
bool Card(const Tokens& t, const GalleryStory& story, bool current,
          ThumbnailCache::Thumbnail thumbnail, ImVec2 min, ImVec2 size) {
  ImGui::SetCursorScreenPos(min);
  const IdScope id(story.id);
  const bool clicked = ImGui::InvisibleButton("##card", size, ImGuiButtonFlags_EnableNav);
  const bool hovered = ImGui::IsItemHovered();
  const ImVec2 max(min.x + size.x, min.y + size.y);
  const Palette& p = *t.colors;
  const float radius = t.Px(metrics::kRadiusPanel);
  ImDrawList& list = *ImGui::GetWindowDrawList();
  list.AddRectFilled(min, max, ToU32(CardFill(p, current, hovered)), radius);
  list.AddRect(min, max, ToU32(current ? p.border_strong : p.border_subtle), radius, t.Px(1.0F));
  const float inset = t.Px(kWellInset);
  const ImVec2 well_min(min.x + inset, min.y + inset);
  const ImVec2 well_max(max.x - inset, min.y + inset + t.Px(kWellHeight));
  list.AddRectFilled(well_min, well_max, ToU32(p.bg_sunken), t.Px(metrics::kRadiusControl));
  Picture(t, thumbnail, well_min, well_max);
  Name(t, story, current, ImVec2(min.x, well_max.y), max);
  ImGui::RenderNavCursor(ImRect(min, max), ImGui::GetItemID());
  if (hovered) {
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
  }
  static_cast<void>(ItemTooltip(t, story.id));
  return clicked;
}

// The longest side, in pixels, the gallery asks thumbnails to be rendered at.
int ThumbnailSide(const Tokens& tokens) noexcept {
  return static_cast<int>(std::lround(tokens.Px(kThumbnailSide)));
}

}  // namespace

std::optional<std::string> StoryGallery(const Tokens& tokens, std::span<const GalleryStory> stories,
                                        std::string_view current, const std::string& mode,
                                        ThumbnailCache& thumbnails, float width) {
  const float gap = tokens.Px(kCardGap);
  const int columns =
      std::max(1, static_cast<int>((width + gap) / (tokens.Px(kCardMinWidth) + gap)));
  const float card_width =
      std::floor((width - (gap * static_cast<float>(columns - 1))) / static_cast<float>(columns));
  const float card_height = tokens.Px(kWellInset + kWellHeight + kNameHeight);
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  std::optional<std::string> clicked;
  const auto per_row = static_cast<std::size_t>(columns);
  for (std::size_t i = 0; i < stories.size(); ++i) {
    const std::size_t column = i % per_row;
    const std::size_t row = i / per_row;
    const ImVec2 min(origin.x + (static_cast<float>(column) * (card_width + gap)),
                     origin.y + (static_cast<float>(row) * (card_height + gap)));
    const GalleryStory& story = stories[i];
    if (Card(tokens, story, story.id == current,
             thumbnails.Get(story.id, mode, ThumbnailSide(tokens)), min,
             ImVec2(card_width, card_height))) {
      clicked = story.id;
    }
  }
  const std::size_t rows = (stories.size() + per_row - 1) / per_row;
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(
      ImVec2(width, std::max(0.0F, (static_cast<float>(rows) * (card_height + gap)) - gap)));
  return clicked;
}

}  // namespace dsb::app_ui
