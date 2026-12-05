#pragma once

#include <string>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/core/forced_state.h"
#include "dsb/core/mode.h"

namespace dsb::services {

/// A live session of one story, for front ends that step it with user input (the GUI). Unlike
/// RenderParams the mode is already typed: the GUI edits a Mode through its pickers.
struct SessionParams {
  std::string story{};       ///< Story id.
  Mode mode{};               ///< Checked against the host's mode space.
  ForcedState forced{};      ///< States the story reads through Ctx::Forced().
  std::string background{};  ///< A background zone of the host; empty: the story's.
  Json args{};               ///< Partial overrides of the story's args; null keeps them.
};

}  // namespace dsb::services
