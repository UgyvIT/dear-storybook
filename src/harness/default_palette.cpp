#include "default_palette.h"

#include <algorithm>
#include <array>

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

constexpr Neutrals kDarkNeutrals{.surface = 0x151821,
                                 .raised = 0x1C202B,
                                 .frame = 0x0B0D11,
                                 .frame_hovered = 0x10131A,
                                 .frame_active = 0x151924,
                                 .control = 0x232838,
                                 .control_hovered = 0x2C3244,
                                 .border = 0x262B38,
                                 .border_strong = 0x353C4D,
                                 .text = 0xE6E9EF,
                                 .text_muted = 0x6B7488};

constexpr Neutrals kLightNeutrals{.surface = 0xFFFFFF,
                                  .raised = 0xFFFFFF,
                                  .frame = 0xF4F5F8,
                                  .frame_hovered = 0xEEF0F4,
                                  .frame_active = 0xE8EBF1,
                                  .control = 0xECEEF3,
                                  .control_hovered = 0xE1E4EB,
                                  .border = 0xE1E4EB,
                                  .border_strong = 0xC9CEDA,
                                  .text = 0x1A1D26,
                                  .text_muted = 0x8089A0};

// Each accent in a lighter variant for dark backgrounds and a deeper one for light
// backgrounds; both reach 4.5:1 against their surface, so links stay readable.
struct Accent {
  std::string_view name;
  Rgb dark;
  Rgb dark_hovered;
  Rgb light;
  Rgb light_hovered;
};

constexpr std::array kAccents{
    Accent{"default", 0x6C8CFF, 0x86A0FF, 0x3D5AFE, 0x5C74FF},
    Accent{"violet", 0xA78BFA, 0xBBA4FC, 0x7C3AED, 0x8B5CF6},
    Accent{"teal", 0x2DD4BF, 0x5EEAD4, 0x0F766E, 0x0D9488},
    Accent{"amber", 0xF5B83D, 0xF8C96A, 0xB45309, 0xD97706},
    Accent{"rose", 0xF472B6, 0xF79AC9, 0xBE185D, 0xDB2777},
};

constexpr std::array<std::string_view, 2> kThemes{"dark", "light"};
constexpr std::array<std::string_view, kAccents.size()> kAccentNames{
    kAccents[0].name, kAccents[1].name, kAccents[2].name, kAccents[3].name, kAccents[4].name};

const Accent& FindAccent(std::string_view name) noexcept {
  const auto* const found = std::ranges::find(kAccents, name, &Accent::name);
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
