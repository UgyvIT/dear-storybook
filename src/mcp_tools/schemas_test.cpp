// Schemas of the testing and diagnostic tools.

#include "schemas.h"

#include <array>
#include <string_view>

#include "schema_builder.h"
#include "test_arguments.h"

namespace dsb::mcp_tools::schemas {
namespace {

using schema::kOptional;

Json Bounded(long long minimum, long long maximum, std::string_view description) {
  Json value = schema::IntegerFrom(minimum, description);
  value["maximum"] = maximum;
  return value;
}

Json DiffResult() {
  return schema::Object(
      {{"identical", schema::Boolean("Not a single pixel differs")},
       {"passed", schema::Boolean("Within the story's tolerance")},
       {"sizeMismatch", schema::Boolean("The sizes differ, which always fails")},
       {"diffPixels", schema::IntegerFrom(0, "Pixels beyond the colour threshold")},
       {"antialiasedPixels", schema::IntegerFrom(0, "Differing pixels tolerated as antialiasing")},
       {"totalPixels", schema::IntegerFrom(0)},
       {"diffRatio", schema::Number("diffPixels / totalPixels")},
       {"diffBounds", schema::Object({{"x", schema::Integer()},
                                      {"y", schema::Integer()},
                                      {"width", schema::IntegerFrom(0)},
                                      {"height", schema::IntegerFrom(0)}},
                                     "The rectangle around the differing pixels")}});
}

Json DiffOptions() {
  return schema::Object({{"threshold", schema::Number("Per-pixel colour distance, 0 to 1")},
                         {"ignoreAntialiasing", schema::Boolean()},
                         {"maxDiffRatio", schema::Number()},
                         {"maxDiffPixels", schema::Integer()}},
                        "The tolerance the story is compared with");
}

Json TestCase() {
  constexpr std::array<std::string_view, 6> kStatuses{"passed",  "failed",  "missing-baseline",
                                                      "updated", "skipped", "error"};
  return schema::Object(
      {{"story", schema::String()},
       {"storyPath", schema::String()},
       {"mode", schema::String()},
       {"modeId", schema::String("The baseline's file name stem")},
       {"kind", schema::Enum(kTestKinds)},
       {"status", schema::Enum(kStatuses)},
       {"message", schema::String("Why it failed, was skipped or what was tolerated")},
       {"metrics", Metrics()},
       {"logs", schema::ArrayOf(LogEntry())},
       {"durationMs", schema::Number()},
       {"diff", DiffResult(), kOptional},
       {"baselinePath", schema::String(), kOptional},
       {"actualPath", schema::String("The image the story draws now"), kOptional},
       {"diffPath", schema::String("Where it differs from the baseline"), kOptional}});
}

}  // namespace

Json RunTestsInput() {
  return schema::Object(
      {{"filter", schema::String("Comma-separated globs on story ids and paths; default: all"),
        kOptional},
       {"kinds", schema::ArrayOf(schema::Enum(kTestKinds), "default: both"), kOptional},
       {"modes",
        schema::ArrayOf(schema::String(),
                        "Mode matrix expressions for every story; default: each story's own "
                        "test modes, else the project's"),
        kOptional},
       {"failFast", schema::Boolean("Stop at the first problem"), kOptional},
       {"includePassed",
        schema::Boolean("List passed, skipped and updated cases too; default: only problems"),
        kOptional},
       {"maxImages", Bounded(0, kMaxTestImages, "Failure images to attach; default 4"),
        kOptional}});
}

Json RunTestsOutput() {
  return schema::Object(
      {{"succeeded", schema::Boolean("No case failed, missed its baseline or had an error")},
       {"total", schema::IntegerFrom(0)},
       {"passed", schema::IntegerFrom(0)},
       {"failed", schema::IntegerFrom(0)},
       {"missing", schema::IntegerFrom(0, "Cases without a baseline")},
       {"updated", schema::IntegerFrom(0)},
       {"skipped", schema::IntegerFrom(0)},
       {"errors", schema::IntegerFrom(0)},
       {"stoppedEarly", schema::Boolean()},
       {"durationMs", schema::Number()},
       {"cases", schema::ArrayOf(TestCase(), "In run order; see includePassed")}});
}

Json DiffInput() {
  return schema::Object(
      {{"story", StoryId()},
       {"mode", schema::String("The mode to compare in; default: the story's first test mode"),
        kOptional}});
}

Json DiffOutput() {
  return schema::Object({{"story", schema::String()},
                         {"mode", schema::String()},
                         {"modeId", schema::String()},
                         {"baselinePath", schema::String()},
                         {"options", DiffOptions()},
                         {"diff", DiffResult()},
                         {"triptych", ImageSize("The attached baseline / actual / diff image")}});
}

Json LogsInput() {
  return schema::Object(
      {{"limit", Bounded(1, kMaxLogLimit, "The most recent this many; default 50"), kOptional},
       {"minLevel", schema::Enum(kLogLevels, "Only messages at this level or above"), kOptional}});
}

Json LogsOutput() {
  const Json entry = schema::Object({{"sequence", schema::IntegerFrom(1)},
                                     {"level", schema::Enum(kLogLevels)},
                                     {"category", schema::String()},
                                     {"message", schema::String()}});
  return schema::Object(
      {{"entries", schema::ArrayOf(entry, "Oldest first")},
       {"dropped", schema::IntegerFrom(0, "Older matching messages the server no longer keeps")}});
}

Json ReloadOutput() {
  static constexpr std::array<std::string_view, 3> kSeverities{"error", "warning", "note"};
  const Json diagnostic =
      schema::Object({{"file", schema::String("As the compiler printed it"), kOptional},
                      {"line", schema::IntegerFrom(1), kOptional},
                      {"column", schema::IntegerFrom(1), kOptional},
                      {"severity", schema::Enum(kSeverities)},
                      {"message", schema::String()}});
  return schema::Object(
      {{"built", schema::Boolean("The build command succeeded")},
       {"restarted", schema::Boolean("The server runs the new program")},
       {"exitCode", schema::Integer("The build command's exit code")},
       {"timedOut", schema::Boolean("The build outlived build.timeoutSec and was stopped")},
       {"durationMs", schema::IntegerFrom(0)},
       {"diagnostics",
        schema::ArrayOf(diagnostic, "In output order; past 100, errors are kept first")},
       {"outputTail", schema::String("The end of the build's output, when it failed"), kOptional}});
}

}  // namespace dsb::mcp_tools::schemas
