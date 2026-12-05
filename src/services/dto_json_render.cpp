// The JSON form of render and matrix results.

#include <nlohmann/json.hpp>

#include "dsb/services/dto_json.h"

namespace dsb::services {
namespace {

Json Size(const Image& image) {
  return Json{{"width", image.Width()}, {"height", image.Height()}};
}

}  // namespace

void to_json(Json& json, const RenderResult& result) {
  json = Json{{"story", result.story},     {"mode", result.mode}, {"image", Size(result.image)},
              {"metrics", result.metrics}, {"logs", result.logs}, {"actions", result.actions},
              {"args", result.args}};
}

void to_json(Json& json, const MatrixCell& cell) {
  json = Json{{"mode", cell.mode}};
  if (cell.metrics) {
    json["metrics"] = *cell.metrics;
  }
  if (cell.error) {
    json["error"] = *cell.error;
  }
}

void to_json(Json& json, const MatrixResult& result) {
  json = Json{{"story", result.story}, {"cells", result.cells}, {"sheet", Size(result.sheet)}};
}

}  // namespace dsb::services
