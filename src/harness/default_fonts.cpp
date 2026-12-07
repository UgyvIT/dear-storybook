#include "dsb/harness/default_fonts.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <string_view>

#include "dsb/assets/fonts.h"
#include "dsb/assets/icons_lucide.h"

namespace dsb::harness {
namespace {

struct FontSpec {
  DefaultFont role;
  assets::Font file;
  std::string_view name;  // the atlas name, which FindDefaultFont looks up
  float size;
  // The text font's descent as a share of its line height. The icon font's em box equals its
  // line height and sits on the baseline, so moving the icons down by the text font's descent
  // makes them fill the text line and centres them on it.
  float descent_share;
};

// Inter: ascent 1984, descent 494 units; JetBrains Mono: ascent 1020, descent 300 units.
constexpr std::array kFonts{
    FontSpec{DefaultFont::kBody, assets::Font::kInterRegular, "dsb Inter Regular", kDefaultFontSize,
             494.0F / 2478.0F},
    FontSpec{DefaultFont::kStrong, assets::Font::kInterSemiBold, "dsb Inter SemiBold",
             kDefaultFontSize, 494.0F / 2478.0F},
    FontSpec{DefaultFont::kMonospace, assets::Font::kJetBrainsMonoRegular,
             "dsb JetBrains Mono Regular", kMonospaceFontSize, 300.0F / 1320.0F},
};

// ImGui keeps the pointer: the ranges must outlive the atlas.
constexpr std::array<ImWchar, 3> kLucideRange{static_cast<ImWchar>(icons::kLucideFirst),
                                              static_cast<ImWchar>(icons::kLucideLast), 0};

ImFontConfig SourceConfig(assets::Font file, std::string_view name, float size) {
  ImFontConfig config;
  const std::span<const unsigned char> bytes = assets::FontBytes(file);
  // ImGui takes a mutable pointer but only reads the data when it does not own it.
  config.FontData = const_cast<unsigned char*>(bytes.data());  // NOLINT(*-const-cast)
  config.FontDataSize = static_cast<int>(bytes.size());
  config.FontDataOwnedByAtlas = false;
  config.SizePixels = size;
  const std::size_t length = std::min(name.size(), sizeof(config.Name) - 1);
  std::ranges::copy(name.substr(0, length), std::begin(config.Name));
  config.Name[length] = '\0';
  return config;
}

void AddFont(ImFontAtlas& atlas, const FontSpec& spec) {
  ImFontConfig text = SourceConfig(spec.file, spec.name, spec.size);
  text.GlyphExcludeRanges = kLucideRange.data();
  atlas.AddFont(&text);

  ImFontConfig icons = SourceConfig(assets::Font::kLucideIcons, "dsb Lucide", spec.size);
  icons.MergeMode = true;
  icons.GlyphOffset = ImVec2(0.0F, spec.size * spec.descent_share);
  atlas.AddFont(&icons);
}

}  // namespace

void AddDefaultFonts(ImFontAtlas& atlas) {
  for (const FontSpec& spec : kFonts) {
    AddFont(atlas, spec);
  }
}

ImFont* FindDefaultFont(const ImFontAtlas& atlas, DefaultFont font) {
  const auto spec = std::ranges::find(kFonts, font, &FontSpec::role);
  for (ImFont* candidate : atlas.Fonts) {
    if (spec->name == candidate->GetDebugName()) {
      return candidate;
    }
  }
  return nullptr;
}

}  // namespace dsb::harness
