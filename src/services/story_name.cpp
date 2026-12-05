#include "story_name.h"

#include <algorithm>
#include <format>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/slug.h"
#include "dsb/base/strings.h"
#include "dsb/base/utf8.h"
#include "dsb/core/mode.h"
#include "dsb/core/mode_parser.h"
#include "dsb/services/dto_save_story.h"
#include "dsb/snapshot/snapshot_store.h"

namespace dsb::services {
namespace {

constexpr unsigned char kFirstPrintable = 0x20;
constexpr unsigned char kDelete = 0x7F;

bool IsControl(char c) {
  const auto byte = static_cast<unsigned char>(c);
  return byte < kFirstPrintable || byte == kDelete;
}

Unexpected<Error> Invalid(std::string message, std::string_view context) {
  return MakeError(ErrorCode::kInvalidArgument, std::move(message), std::string(context));
}

}  // namespace

Expected<std::string> CheckStoryName(std::string_view name) {
  const std::string_view trimmed = Trim(name);
  if (trimmed.empty()) {
    return Invalid("The new story needs a name", name);
  }
  if (trimmed.size() > kMaxStoryNameBytes) {
    return Invalid(std::format("The story name is {} bytes long; at most {} are allowed",
                               trimmed.size(), kMaxStoryNameBytes),
                   name);
  }
  if (!utf8::IsValid(trimmed)) {
    return Invalid("The story name is not valid UTF-8", name);
  }
  if (std::ranges::any_of(trimmed, IsControl)) {
    return Invalid("The story name must not contain control characters", name);
  }
  return std::string(trimmed);
}

Expected<std::string> NewStoryId(const ComponentEntry& component, std::string_view name) {
  std::string id = MakeStoryId(component.title, name);
  for (const StoryEntry& story : component.stories) {
    if (story.id == id) {
      return Invalid(std::format("The name '{}' gives the id '{}', which the story '{}' of '{}' "
                                 "already has; choose another name",
                                 name, id, story.name, component.title),
                     id);
    }
  }
  // Every story has baselines, so its id must be able to name their files in any mode.
  if (Expected<void> valid = snapshot::ValidateSnapshotKey(id, ModeId(Mode{})); !valid) {
    return Invalid(
        std::format("The story id cannot name baseline files: {}", valid.error().message), id);
  }
  return id;
}

}  // namespace dsb::services
