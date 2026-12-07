#include "default_palette.h"

#include <algorithm>
#include <array>
#include <span>
#include <string_view>

namespace dsb::harness {
namespace {

struct Neutrals {
  Rgb surface;
  Rgb raised;
  Rgb frame;
  Rgb frame_hovered;
  Rgb frame_active;
  Rgb control;
  Rgb control_hovered;
  Rgb border;
  Rgb border_strong;
  Rgb text;
  Rgb text_muted;
};

// Greys without a tint, the workbench's own.
constexpr Neutrals kDarkNeutrals{.surface = 0x171717,
                                 .raised = 0x1F1F1F,
                                 .frame = 0x0C0C0C,
                                 .frame_hovered = 0x111111,
                                 .frame_active = 0x161616,
                                 .control = 0x252525,
                                 .control_hovered = 0x2E2E2E,
                                 .border = 0x262626,
                                 .border_strong = 0x3A3A3A,
                                 .text = 0xEDEDED,
                                 .text_muted = 0x7A7A7A};

constexpr Neutrals kLightNeutrals{.surface = 0xFFFFFF,
                                  .raised = 0xFFFFFF,
                                  .frame = 0xF5F5F5,
                                  .frame_hovered = 0xEFEFEF,
                                  .frame_active = 0xE9E9E9,
                                  .control = 0xEDEDED,
                                  .control_hovered = 0xE2E2E2,
                                  .border = 0xE5E5E5,
                                  .border_strong = 0xCCCCCC,
                                  .text = 0x171717,
                                  .text_muted = 0x737373};

// Each accent in a lighter variant for dark backgrounds and a deeper one for light
// backgrounds; both reach 4.5:1 against their surface, so links stay readable. The default
// is monochrome, as the workbench's: light grey on dark, near-black on light; the others
// are colours a mode asks for by name.
struct Accent {
  std::string_view name;
  Rgb dark;
  Rgb dark_hovered;
  Rgb light;
  Rgb light_hovered;
};

constexpr std::array kAccents{
    Accent{"default", 0xE0E0E0, 0xF5F5F5, 0x1C1C1C, 0x000000},
    Accent{"violet", 0xA78BFA, 0xBBA4FC, 0x7C3AED, 0x8B5CF6},
    Accent{"teal", 0x2DD4BF, 0x5EEAD4, 0x0F766E, 0x0D9488},
    Accent{"amber", 0xF5B83D, 0xF8C96A, 0xB45309, 0xD97706},
    Accent{"rose", 0xF472B6, 0xF79AC9, 0xBE185D, 0xDB2777},
};

constexpr std::array<std::string_view, 2> kThemes{"dark", "light"};
constexpr std::array<std::string_view, kAccents.size()> kAccentNames{
    kAccents[0].name, kAccents[1].name, kAccents[2].name, kAccents[3].name, kAccents[4].name};

const Accent& FindAccent(std::string_view name) noexcept {
  const auto found = std::ranges::find(kAccents, name, &Accent::name);
  return found != kAccents.end() ? *found : kAccents.front();
}

}  // namespace

std::span<const std::string_view> PaletteThemes() noexcept {
  return kThemes;
}

std::span<const std::string_view> PaletteAccents() noexcept {
  return kAccentNames;
}

ThemePalette ResolvePalette(std::string_view theme, std::string_view accent_name) noexcept {
  const bool dark = theme != "light";
  const Neutrals& neutrals = dark ? kDarkNeutrals : kLightNeutrals;
  const Accent& accent = FindAccent(accent_name);
  return {.dark = dark,
          .surface = neutrals.surface,
          .raised = neutrals.raised,
          .frame = neutrals.frame,
          .frame_hovered = neutrals.frame_hovered,
          .frame_active = neutrals.frame_active,
          .control = neutrals.control,
          .control_hovered = neutrals.control_hovered,
          .border = neutrals.border,
          .border_strong = neutrals.border_strong,
          .text = neutrals.text,
          .text_muted = neutrals.text_muted,
          .accent = dark ? accent.dark : accent.light,
          .accent_hovered = dark ? accent.dark_hovered : accent.light_hovered};
}

}  // namespace dsb::harness
