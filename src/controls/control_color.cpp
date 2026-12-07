#include "control_color.h"

#include <array>
#include <utility>
#include <variant>

#include <imgui.h>

#include "control_row.h"

namespace dsb::controls {
namespace {

constexpr auto kColorFlags =
    static_cast<ImGuiColorEditFlags>(static_cast<unsigned>(ImGuiColorEditFlags_DisplayHex)
                                     | static_cast<unsigned>(ImGuiColorEditFlags_AlphaBar)
                                     | static_cast<unsigned>(ImGuiColorEditFlags_AlphaPreviewHalf));

}  // namespace

bool DrawColor(const describe::Field& field, describe::ArgBuffers& buffers) {
  const describe::FieldValue current = field.Get();
  const auto* held = std::get_if<describe::Color4>(&current);
  const describe::Color4 colour = held != nullptr ? *held : describe::Color4{};
  std::array<float, 4> rgba{colour.r, colour.g, colour.b, colour.a};
  if (!ImGui::ColorEdit4(kValueId, rgba.data(), kColorFlags)) {
    return false;
  }
  const describe::Color4 edited{.r = rgba[0], .g = rgba[1], .b = rgba[2], .a = rgba[3]};
  return ApplyValue(field, describe::FieldValue(std::in_place_type<describe::Color4>, edited),
                    buffers);
}

}  // namespace dsb::controls
