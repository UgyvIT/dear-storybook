#pragma once

#include <imgui.h>

#include "demo/ui/Tone.h"

namespace demo::ui::detail {

/// The icon of a tone in the square at `min` of side `size`: a ring around an "i" (Neutral and
/// Info), a check (Success), a "!" (Warning) or a cross (Danger). It says what the tone's colour
/// says, for readers who cannot tell the colours apart. Drawn, so it needs no icon font.
void DrawToneIcon(ImDrawList& list, ImVec2 min, float size, Tone tone, ImU32 color);

}  // namespace demo::ui::detail
