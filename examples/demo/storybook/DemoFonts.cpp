#include "DemoFonts.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <span>
#include <string_view>

#include "dsb/assets/fonts.h"
#include "dsb/assets/icons_lucide.h"

#include "demo/ui/Tokens.h"

namespace demo::storybook {
namespace {

struct FontSpec {
  dsb::assets::Font file;
  std::string_view name;  // the atlas name, which FindDemoFonts looks for
  // The text font's descent as a share of its line height. Lucide's em box equals the line
  // height and sits on the baseline; moving the icons down by the descent centres them on the
  // line.
  float descentShare;
};

// Inter: ascent 1984, descent 494 units; JetBrains Mono: ascent 1020, descent 300 units.
constexpr FontSpec kRegular{dsb::assets::Font::kInterRegular, "demo Inter Regular",
                            494.0F / 2478.0F};
constexpr FontSpec kSemibold{dsb::assets::Font::kInterSemiBold, "demo Inter SemiBold",
                             494.0F / 2478.0F};
constexpr FontSpec kMono{dsb::assets::Font::kJetBrainsMonoRegular, "demo JetBrains Mono",
                         300.0F / 1320.0F};

// Dear ImGui keeps the pointer, so the range must outlive the atlas.
constexpr std::array<ImWchar, 3> kLucideRange{static_cast<ImWchar>(dsb::icons::kLucideFirst),
                                              static_cast<ImWchar>(dsb::icons::kLucideLast), 0};

ImFontConfig SourceConfig(dsb::assets::Font file, std::string_view name) {
  ImFontConfig config;
  const std::span<const unsigned char> bytes = dsb::assets::FontBytes(file);
  // ImGui takes a mutable pointer, but only reads data it does not own.
  config.FontData = const_cast<unsigned char*>(bytes.data());  // NOLINT(*-const-cast)
  config.FontDataSize = static_cast<int>(bytes.size());
  config.FontDataOwnedByAtlas = false;
  config.SizePixels = ui::tokens::kFontSizeBody;
  const std::size_t length = std::min(name.size(), sizeof(config.Name) - 1);
  std::ranges::copy(name.substr(0, length), std::begin(config.Name));
  config.Name[length] = '\0';
  return config;
}

void AddFont(ImFontAtlas& atlas, const FontSpec& spec) {
  ImFontConfig text = SourceConfig(spec.file, spec.name);
  text.GlyphExcludeRanges = kLucideRange.data();  // Inter has glyphs of its own there
  atlas.AddFont(&text);

  ImFontConfig icons = SourceConfig(dsb::assets::Font::kLucideIcons, "demo Lucide");
  icons.MergeMode = true;
  icons.GlyphOffset = ImVec2(0.0F, ui::tokens::kFontSizeBody * spec.descentShare);
  atlas.AddFont(&icons);
}

ImFont* Find(const ImFontAtlas& atlas, const FontSpec& spec) {
  const auto found = std::ranges::find_if(
      atlas.Fonts, [&spec](const ImFont* font) { return spec.name == font->GetDebugName(); });
  return found != atlas.Fonts.end() ? *found : nullptr;
}

}  // namespace

void AddDemoFonts(ImFontAtlas& atlas) {
  for (const FontSpec& spec : {kRegular, kSemibold, kMono}) {
    AddFont(atlas, spec);
  }
}

ui::ThemeFonts FindDemoFonts(const ImFontAtlas& atlas) {
  return {.regular = Find(atlas, kRegular),
          .semibold = Find(atlas, kSemibold),
          .mono = Find(atlas, kMono)};
}

}  // namespace demo::storybook
