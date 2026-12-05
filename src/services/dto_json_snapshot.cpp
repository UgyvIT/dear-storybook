// The JSON form of test runs, diffs, baselines and logs.

#include <filesystem>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

#include "dsb/services/dto_json.h"

namespace dsb {

void to_json(Json& json, const DiffResult& diff) {
  json = Json{{"identical", diff.identical},
              {"passed", diff.passed},
              {"sizeMismatch", diff.size_mismatch},
              {"diffPixels", diff.diff_pixels},
              {"antialiasedPixels", diff.antialiased_pixels},
              {"totalPixels", diff.total_pixels},
              {"diffRatio", diff.diff_ratio},
              {"diffBounds",
               {{"x", diff.diff_bounds.x},
                {"y", diff.diff_bounds.y},
                {"width", diff.diff_bounds.width},
                {"height", diff.diff_bounds.height}}}};
}

void to_json(Json& json, const DiffOptions& options) {
  json = Json{{"threshold", options.threshold},
              {"ignoreAntialiasing", options.ignore_antialiasing},
              {"maxDiffRatio", options.max_diff_ratio},
              {"maxDiffPixels", options.max_diff_pixels}};
}

}  // namespace dsb

namespace dsb::snapshot {
namespace {

void SetPath(Json& json, std::string_view key, const std::filesystem::path& path) {
  if (!path.empty()) {
    json[std::string(key)] = path.generic_string();
  }
}

}  // namespace

void to_json(Json& json, const TestCaseResult& result) {
  json = Json{{"story", result.story_id},
              {"storyPath", result.story_path},
              {"mode", result.mode},
              {"modeId", result.mode_id},
              {"kind", TestKindName(result.kind)},
              {"status", TestStatusName(result.status)},
              {"message", result.message},
              {"metrics", result.metrics},
              {"logs", result.logs},
              {"durationMs", result.duration_ms}};
  if (result.kind == TestKind::kSnapshot && result.diff.total_pixels > 0) {
    json["diff"] = result.diff;
  }
  SetPath(json, "baselinePath", result.baseline_path);
  SetPath(json, "actualPath", result.actual_path);
  SetPath(json, "diffPath", result.diff_path);
}

void to_json(Json& json, const TestRunResult& result) {
  json = Json{{"succeeded", result.Succeeded()},
              {"total", result.Total()},
              {"passed", result.passed},
              {"failed", result.failed},
              {"missing", result.missing},
              {"updated", result.updated},
              {"skipped", result.skipped},
              {"errors", result.errors},
              {"stoppedEarly", result.stopped_early},
              {"durationMs", result.duration_ms},
              {"cases", result.cases}};
}

}  // namespace dsb::snapshot

namespace dsb::services {

void to_json(Json& json, const DiffReport& report) {
  json = Json{
      {"story", report.story},
      {"mode", report.mode},
      {"modeId", report.mode_id},
      {"baselinePath", report.baseline_path.generic_string()},
      {"options", report.options},
      {"diff", report.diff},
      {"triptych", {{"width", report.triptych.Width()}, {"height", report.triptych.Height()}}}};
}

void to_json(Json& json, const LogItem& item) {
  json = Json{{"sequence", item.sequence},
              {"level", LogLevelName(item.level)},
              {"category", item.category},
              {"message", item.message}};
}

void to_json(Json& json, const LogsResult& result) {
  json = Json{{"entries", result.entries}, {"dropped", result.dropped}};
}

void to_json(Json& json, const BaselineResult& result) {
  json = Json{{"story", result.story},
              {"mode", result.mode},
              {"modeId", result.mode_id},
              {"path", result.path.generic_string()},
              {"hadBaseline", result.had_baseline},
              {"changed", result.changed},
              {"width", result.width},
              {"height", result.height}};
}

}  // namespace dsb::services
