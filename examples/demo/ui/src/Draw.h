#pragma once

// Drawing helpers shared by the demo::ui components. Every colour passes through Faded, so
// custom drawing dims inside ImGui::BeginDisabled exactly like the stock widgets.

#include <string_view>
#include <vector>

#include <imgui.h>

namespace demo::ui::detail {

/// Pushes a font at a size for the scope's lifetime. A null font keeps the current font and
/// changes only the size. `size` is unscaled: Dear ImGui applies style.FontScaleMain.
class ScopedFont {
 public:
  ScopedFont(ImFont* font, float size) { ImGui::PushFont(font, size); }
  ScopedFont(const ScopedFont&) = delete;
  ScopedFont& operator=(const ScopedFont&) = delete;
  ScopedFont(ScopedFont&&) = delete;
  ScopedFont& operator=(ScopedFont&&) = delete;
  ~ScopedFont() { ImGui::PopFont(); }
};

/// `color` with the current style alpha applied, and its own alpha multiplied by `opacity`.
[[nodiscard]] ImU32 Faded(ImU32 color, float opacity = 1.0F);

/// A rounded box: an optional fill, and an optional outline drawn inside the bounds. A colour
/// with zero alpha is not drawn.
struct BoxStyle {
  ImU32 fill = 0;
  ImU32 border = 0;
  float borderWidth = 1.0F;
  float rounding = 0.0F;
};

void DrawBox(ImDrawList& list, ImVec2 min, ImVec2 max, const BoxStyle& style);

/// The part of a text that fits a width in the current font.
struct FittedText {
  std::string_view shown{};  ///< The whole text, or the prefix before the ellipsis.
  bool truncated = false;    ///< An ellipsis follows `shown`.
  float width = 0.0F;        ///< Of `shown` and the ellipsis together.
};

/// `text` as it fits `max_width` in the current font: whole, or cut at a character boundary
/// and followed by an ellipsis, or nothing where not even the ellipsis fits. Trailing spaces
/// before the ellipsis are dropped.
[[nodiscard]] FittedText FitText(std::string_view text, float max_width);

/// The lines `text` wraps into at `width` in the current font, broken after spaces where it
/// can, and at explicit line breaks.
[[nodiscard]] std::vector<std::string_view> WrapLines(std::string_view text, float width);

/// Draws `text` with its top-left corner at `position` in the current font.
void DrawText(ImDrawList& list, ImVec2 position, ImU32 color, const FittedText& text);

/// A busy indicator: a faint ring with a three-quarter arc on it that turns once per second
/// with Dear ImGui's clock, or stands still when `still` (reduced motion).
void DrawSpinner(ImDrawList& list, ImVec2 centre, float radius, ImU32 color, bool still);

/// A check mark filling the square at `min` of side `size`, as in a checked box.
void DrawCheck(ImDrawList& list, ImVec2 min, float size, ImU32 color);

/// Where a chevron points.
enum class ChevronDirection {
  Down,   ///< The opener of a select.
  Left,   ///< Back: the previous month of a calendar.
  Right,  ///< Forward.
};

/// A chevron `size` across, centred on `centre`, pointing `direction`.
void DrawChevron(ImDrawList& list, ImVec2 centre, float size, ImU32 color,
                 ChevronDirection direction = ChevronDirection::Down);

/// The y at which a line of the current font sits vertically centred in [top, top + height],
/// on a whole pixel.
[[nodiscard]] float CentredTextTop(float top, float height);

}  // namespace demo::ui::detail
