#pragma once

// IMGUI_USER_CONFIG of the Dear ImGui that DearStorybook builds (DSB_DETERMINISTIC_IMGUI). Every
// translation unit that includes imgui.h sees this file, so it only declares and forwards; the
// implementations are compiled once, with strict floating point, in dsb_imgui_config.
//
// Three things change against stock Dear ImGui:
// - IM_ASSERT goes to a replaceable handler (dsb_imgui_support.h).
// - Transcendental math uses dsb::det (dsb_det_math.h), which is bit-identical on every
//   platform, and ImRsqrt uses an exact division instead of the SSE approximation, whose result
//   differs between CPU vendors. Exact IEEE operations (fabs, sqrt, fmod, ceil) keep libm.
// - Obsolete functions are disabled.

#include <cmath>
#include <cstdlib>

#include "dsb_det_math.h"
#include "dsb_imgui_support.h"

// NOLINTBEGIN(cppcoreguidelines-macro-usage, readability-identifier-naming): ImGui's names.

// Lets code tell whether this configuration (and so the assertion hook) is active.
#define DSB_IMGUI_CONFIG 1

#define IM_ASSERT(_EXPR) \
  ((_EXPR) ? static_cast<void>(0) : ::dsb::ImGuiAssertFail(#_EXPR, __FILE__, __LINE__))

#define IMGUI_DISABLE_OBSOLETE_FUNCTIONS

#define IMGUI_DISABLE_DEFAULT_MATH_FUNCTIONS
#define ImFabs(X) std::fabs(static_cast<float>(X))
#define ImSqrt(X) std::sqrt(static_cast<float>(X))
#define ImFmod(X, Y) std::fmod(static_cast<float>(X), static_cast<float>(Y))
#define ImCeil(X) std::ceil(static_cast<float>(X))
#define ImAtof(STR) std::atof(STR)

inline float ImCos(float x) noexcept {
  return dsb::det::Cos(x);
}
inline float ImSin(float x) noexcept {
  return dsb::det::Sin(x);
}
inline float ImAcos(float x) noexcept {
  return dsb::det::Acos(x);
}
inline float ImAtan2(float y, float x) noexcept {
  return dsb::det::Atan2(y, x);
}
inline float ImPow(float x, float y) noexcept {
  return dsb::det::Pow(x, y);
}
inline double ImPow(double x, double y) noexcept {
  return dsb::det::Pow(x, y);
}
inline float ImLog(float x) noexcept {
  return dsb::det::Log(x);
}
inline double ImLog(double x) noexcept {
  return dsb::det::Log(x);
}
inline int ImAbs(int x) noexcept {
  return x < 0 ? -x : x;
}
inline float ImAbs(float x) noexcept {
  return std::fabs(x);
}
inline double ImAbs(double x) noexcept {
  return std::fabs(x);
}
inline float ImSign(float x) noexcept {
  return x < 0.0F ? -1.0F : (x > 0.0F ? 1.0F : 0.0F);
}
inline double ImSign(double x) noexcept {
  return x < 0.0 ? -1.0 : (x > 0.0 ? 1.0 : 0.0);
}
inline float ImRsqrt(float x) noexcept {
  return 1.0F / std::sqrt(x);
}
inline float ImRsqrtPrecise(float x) noexcept {
  return 1.0F / std::sqrt(x);
}
inline double ImRsqrt(double x) noexcept {
  return 1.0 / std::sqrt(x);
}

// NOLINTEND(cppcoreguidelines-macro-usage, readability-identifier-naming)
