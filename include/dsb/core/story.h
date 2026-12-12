#pragma once

#include <functional>
#include <string_view>
#include <vector>

#include "dsb/core/budget.h"
#include "dsb/core/ctx.h"
#include "dsb/core/decorators.h"
#include "dsb/core/forced_state.h"
#include "dsb/core/play.h"
#include "dsb/core/snapshot_options.h"

namespace dsb {

/// One story: a named starting point for the component's props, optionally with its own
/// render function, play script, test modes, budget, decorators and snapshot settings.
template <class Props>
struct Story {
  std::string_view name{};                     ///< "Long text"; part of the story id.
  std::string_view doc{};                      ///< Markdown.
  std::function<void(Props&)> args{};          ///< Changes Props{} into this story's args.
  std::function<void(Props&, Ctx&)> render{};  ///< Replaces the component's render.
  std::function<void(Play&)> play{};           ///< Interaction script.
  std::vector<std::string_view> modes{};       ///< Test modes instead of the defaults.
  Budget budget{};
  Decorators decorators{};
  SnapshotOptions snapshot{};
  ForcedState forced{};  ///< Initial state when the session supplies no forced flags.
};

}  // namespace dsb
