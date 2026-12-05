// The JSON form of the core and harness types that service results carry.

#include <optional>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

#include "dsb/base/log.h"
#include "dsb/services/dto_json.h"

namespace dsb {
namespace {

// Sets `key` only when the optional holds a value.
template <class T>
void SetIfPresent(Json& json, std::string_view key, const std::optional<T>& value) {
  if (value) {
    json[std::string(key)] = *value;
  }
}

}  // namespace

void to_json(Json& json, const Budget& budget) {
  json = Json::object();
  SetIfPresent(json, "maxRenderMs", budget.max_render_ms);
  SetIfPresent(json, "maxVertices", budget.max_vertices);
  SetIfPresent(json, "maxDrawCommands", budget.max_draw_commands);
}

void to_json(Json& json, const SnapshotOptions& options) {
  json = Json{{"skip", options.skip}};
  if (!options.skip_reason.empty()) {
    json["skipReason"] = options.skip_reason;
  }
  SetIfPresent(json, "threshold", options.threshold);
  SetIfPresent(json, "maxDiffRatio", options.max_diff_ratio);
  SetIfPresent(json, "maxDiffPixels", options.max_diff_pixels);
}

void to_json(Json& json, const Error& error) {
  json = Json{{"code", ErrorCodeName(error.code)}, {"message", error.message}};
  if (!error.context.empty()) {
    json["context"] = error.context;
  }
}

}  // namespace dsb

namespace dsb::harness {

void to_json(Json& json, const StoryMetrics& metrics) {
  json = Json{{"vertices", metrics.vertices},
              {"indices", metrics.indices},
              {"drawCommands", metrics.draw_commands},
              {"drawLists", metrics.draw_lists},
              {"renderTimeUs", metrics.render_time_us},
              {"imageWidth", metrics.image_width},
              {"imageHeight", metrics.image_height},
              {"warningCount", metrics.warning_count},
              {"skippedCallbacks", metrics.skipped_callbacks}};
}

void to_json(Json& json, const LogEntry& entry) {
  json = Json{{"level", LogLevelName(entry.level)},
              {"source", LogSourceName(entry.source)},
              {"message", entry.message},
              {"frame", entry.frame}};
}

void to_json(Json& json, const ActionRecord& action) {
  json = Json{{"name", action.name},
              {"payload", action.payload},
              {"frame", action.frame},
              {"time", action.time}};
}

}  // namespace dsb::harness
