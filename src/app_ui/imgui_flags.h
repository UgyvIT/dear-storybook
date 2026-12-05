#pragma once

namespace dsb::app_ui {

/// ORs ImGui flags. They are plain ints, and combining them directly trips clang-tidy's
/// signed-bitwise check (rightly: the sign bit is a flag in some enums); this ORs them as
/// unsigned and hands back the int ImGui wants.
template <typename... Flag>
[[nodiscard]] constexpr int CombineFlags(Flag... flags) noexcept {
  return static_cast<int>((static_cast<unsigned>(flags) | ...));
}

}  // namespace dsb::app_ui
