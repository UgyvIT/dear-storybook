#pragma once

#include <cstddef>

namespace demo::ui {

/// The meaning a component conveys with colour. Colour is never the only signal: every toned
/// component says the same in words or with an icon.
enum class Tone {
  Neutral,  ///< No particular meaning.
  Info,     ///< Something worth knowing.
  Success,  ///< Something went well.
  Warning,  ///< Something needs attention soon.
  Danger,   ///< Something failed, or an action destroys data.
};

/// The number of tones, for tables indexed by Tone.
inline constexpr std::size_t kToneCount = 5;

}  // namespace demo::ui
