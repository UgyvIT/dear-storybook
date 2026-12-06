#include "session_service.h"

#include <string>
#include <utility>

#include "lookup.h"
#include "render_setup.h"

namespace dsb::services {
namespace {

bool HasOverrides(const Json& args) {
  return !args.is_null() && !(args.is_object() && args.empty());
}

}  // namespace

Expected<std::unique_ptr<harness::StorySession>> OpenStorySession(const Registry& registry,
                                                                  HostAdapter& adapter,
                                                                  const SessionParams& params) {
  const Expected<const StoryEntry*> story = FindStory(registry, params.story);
  if (!story) {
    return Unexpected(story.error());
  }
  const ModeSpace space = adapter.Modes();
  if (Expected<void> valid = ValidateMode(params.mode, space); !valid) {
    return Unexpected(std::move(valid).error());
  }
  Expected<std::string> background = ResolveBackground(params.background, space);
  if (!background) {
    return Unexpected(std::move(background).error());
  }
  Expected<std::unique_ptr<harness::StorySession>> session =
      harness::StorySession::Create(**story, {.mode = params.mode,
                                              .adapter = &adapter,
                                              .background = std::move(*background),
                                              .forced = params.forced});
  if (!session) {
    return session;
  }
  if (HasOverrides(params.args)) {
    if (Expected<void> applied = (*session)->ApplyArgsJson(params.args, params.read_only);
        !applied) {
      return Unexpected(std::move(applied).error());
    }
  }
  return session;
}

}  // namespace dsb::services
