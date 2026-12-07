#pragma once

#include <memory>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/core/args_instance.h"
#include "dsb/core/registry.h"
#include "dsb/describe/json_codec.h"

namespace dsb::services {

/// A fresh args instance of the story. Fails with kInternal for an entry that makes none,
/// which only a hand-built registry entry can do.
[[nodiscard]] Expected<std::unique_ptr<ArgsInstance>> MakeStoryArgs(const StoryEntry& story);

/// A fresh args instance of the story with `overrides` (a JSON object, or null) applied as a
/// render applies them; fails like describe::ApplyJson on ones that do not fit.
[[nodiscard]] Expected<std::unique_ptr<ArgsInstance>> StoryArgsWith(
    const StoryEntry& story, const Json& overrides,
    describe::ReadOnly read_only = describe::ReadOnly::kRefuse);

/// An args instance of the component's first story, for what all its stories share: the
/// props' defaults and schema.
[[nodiscard]] Expected<std::unique_ptr<ArgsInstance>> MakeComponentArgs(
    const ComponentEntry& component);

}  // namespace dsb::services
