#pragma once

#include <array>
#include <cstddef>

#include <imgui.h>

#include "demo/ui/Tone.h"

namespace demo::ui {

/// The accent: primary actions, focus and accent-coloured text. Colours are packed ImU32.
struct AccentColors {
  ImU32 fill = 0;  ///< Primary buttons.
  ImU32 fillHovered = 0;
  ImU32 fillActive = 0;
  ImU32 onFill = 0;     ///< Text and icons on any of the fills.
  ImU32 text = 0;       ///< Accent-coloured text on the surface: ghost buttons, links.
  ImU32 focusRing = 0;  ///< The keyboard focus outline.
};

/// The colours of one Tone.
struct ToneColors {
  ImU32 indicator = 0;  ///< The tone at full strength: status dots and icons.
  ImU32 text = 0;       ///< Tone-coloured text on the surface and on `soft`.
  ImU32 soft = 0;       ///< A quiet tinted background.
  ImU32 border = 0;     ///< Outlines in the tone.
  ImU32 solid = 0;      ///< A strong fill, such as a danger button.
  ImU32 solidHovered = 0;
  ImU32 solidActive = 0;
  ImU32 onSolid = 0;  ///< Text and icons on any of the solid fills.
};

/// Every colour of a theme, by role. Text colours reach WCAG AA (4.5:1) on the backgrounds
/// they are meant for, indicators and focus rings 3:1; the demo's theme tests check that.
struct Palette {
  ImU32 surface = 0;  ///< What components sit on: the window background.
  ImU32 raised = 0;   ///< Popups and tooltips.
  ImU32 sunken = 0;   ///< Inputs and wells.
  ImU32 control = 0;  ///< Neutral controls, such as secondary buttons.
  ImU32 controlHovered = 0;
  ImU32 controlActive = 0;
  ImU32 subtleHovered = 0;  ///< A borderless control (ghost button) under the mouse.
  ImU32 subtleActive = 0;
  ImU32 border = 0;        ///< Separators.
  ImU32 borderStrong = 0;  ///< Outlines of controls.
  ImU32 track = 0;         ///< The empty part of a slider or a progress bar.
  ImU32 text = 0;
  ImU32 textSecondary = 0;
  ImU32 textMuted = 0;  ///< Hints and placeholders; never essential text.
  ImU32 shadow = 0;     ///< Under elevated surfaces: translucent black, laid on in layers.
  AccentColors accent{};
  std::array<ToneColors, kToneCount> tones{};

  [[nodiscard]] const ToneColors& ForTone(Tone tone) const noexcept {
    return tones[static_cast<std::size_t>(tone)];
  }
};

}  // namespace demo::ui
