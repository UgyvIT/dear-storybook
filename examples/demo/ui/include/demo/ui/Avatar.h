#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "demo/ui/Size.h"
#include "demo/ui/Tone.h"

namespace demo::ui {

struct AvatarProps {
  std::string_view name = "Ada Lovelace";  ///< The initials come from its first and last word.
  Size size = Size::Medium;
  Tone tone = Tone::Neutral;
  bool square = false;  ///< Rounded corners instead of a circle: for teams and organisations.
  std::optional<Tone> status{};  ///< A dot at the bottom right, such as Success for online.
};

struct AvatarResult {
  bool clicked = false;
  bool hovered = false;
};

/// A person's or a team's initials in a tinted disc, as tall as a control of its size. The
/// name shows in a tooltip; an optional status dot sits at the bottom right, ringed in the
/// surface colour. `id` is the Dear ImGui id, unique in the window ("##owner").
AvatarResult Avatar(const char* id, const AvatarProps& props = {});

/// The initials Avatar shows for `name`: the first characters of its first and last word, in
/// upper case where that is ASCII. "Ada Lovelace" gives "AL", "Plato" gives "P".
[[nodiscard]] std::string Initials(std::string_view name);

template <class V>
void Describe(AvatarProps& p, V& v) {
  v.field("name", p.name).doc("The full name; the avatar shows its initials.");
  v.field("size", p.size);
  v.field("tone", p.tone).doc("Tints the disc; Neutral suits people, tones suit categories.");
  v.field("square", p.square).doc("Rounded corners: for teams and organisations.");
  v.field("status", p.status).doc("A dot at the bottom right; pair it with words elsewhere.");
}

}  // namespace demo::ui
