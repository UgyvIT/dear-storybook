// The JSON form of a saved story.

#include <nlohmann/json.hpp>

#include "dsb/services/dto_json.h"

namespace dsb::services {

void to_json(Json& json, const SaveStoryResult& result) {
  json = Json{{"storyId", result.story_id},   {"name", result.name},
              {"code", result.code},          {"file", result.file.generic_string()},
              {"canApply", result.can_apply}, {"blockedReason", result.blocked_reason},
              {"applied", result.applied}};
}

}  // namespace dsb::services
