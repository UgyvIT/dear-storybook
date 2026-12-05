#include "dsb/services/dto_json.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <nlohmann/json.hpp>

#include "strict_object.h"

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

}  // namespace dsb

namespace dsb::services {
namespace {

constexpr std::array<std::string_view, 1> kListFilterKeys{"filter"};

}  // namespace

void to_json(Json& json, const ComponentSummary& summary) {
  json =
      Json{{"id", summary.id},     {"title", summary.title}, {"category", summary.category},
           {"name", summary.name}, {"doc", summary.doc},     {"storyCount", summary.story_count}};
}

void to_json(Json& json, const ListComponentsResult& result) {
  json = Json{{"components", result.components}};
}

void to_json(Json& json, const StorySummary& summary) {
  json = Json{{"id", summary.id},
              {"component", summary.component},
              {"name", summary.name},
              {"hasPlay", summary.has_play}};
}

void to_json(Json& json, const ListStoriesResult& result) {
  json = Json{{"stories", result.stories}};
}

void to_json(Json& json, const StoryInfo& info) {
  json = Json{{"story", info.story},
              {"path", info.path},
              {"doc", info.doc},
              {"component", info.component},
              {"schema", info.schema},
              {"args", info.args},
              {"overrides", info.overrides},
              {"snippet", info.snippet},
              {"siblings", info.siblings},
              {"modes", info.modes},
              {"budget", info.budget},
              {"snapshot", info.snapshot},
              {"hasCustomRender", info.has_custom_render}};
}

Expected<ListFilter> ListFilterFromJson(const Json& json) {
  if (json.is_null()) {
    return ListFilter{};
  }
  const Expected<JsonObjectReader> reader = ObjectAt(json, "", kListFilterKeys);
  if (!reader) {
    return Unexpected(reader.error());
  }
  Expected<std::string> pattern = reader->String("filter", "");
  if (!pattern) {
    return Unexpected(std::move(pattern).error());
  }
  return ListFilter{.pattern = std::move(pattern).value()};
}

}  // namespace dsb::services
