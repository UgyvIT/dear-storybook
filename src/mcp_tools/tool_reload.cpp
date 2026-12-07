// reload: rebuilds the storybook and restarts it, so that changed C++ source shows.

#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/services/build_runner.h"

#include "schemas.h"
#include "tool_arguments.h"
#include "tools.h"

namespace dsb::mcp_tools {
namespace {

Json DiagnosticJson(const services::Diagnostic& diagnostic) {
  Json json = Json::object();
  if (!diagnostic.file.empty()) {
    json["file"] = diagnostic.file;
  }
  if (diagnostic.line > 0) {
    json["line"] = diagnostic.line;
  }
  if (diagnostic.column > 0) {
    json["column"] = diagnostic.column;
  }
  json["severity"] = diagnostic.severity;
  json["message"] = diagnostic.message;
  return json;
}

Json BuildJson(const services::BuildResult& build, bool restarted) {
  Json diagnostics = Json::array();
  for (const services::Diagnostic& diagnostic : build.diagnostics) {
    diagnostics.push_back(DiagnosticJson(diagnostic));
  }
  Json json = {{"built", build.built},
               {"restarted", restarted},
               {"exitCode", build.exit_code},
               {"timedOut", build.timed_out},
               {"durationMs", build.duration.count()},
               {"diagnostics", std::move(diagnostics)}};
  if (!build.built) {
    json["outputTail"] = build.output_tail;
  }
  return json;
}

mcp::ToolResult Reload(const services::WorkbenchService& service, const WorkerRestart& restart,
                       const Json& arguments) {
  if (const Expected<JsonObjectReader> reader =
          ReadArguments(arguments, std::span<const std::string_view>{});
      !reader) {
    return mcp::ToolResult::Failure(reader.error());
  }
  if (!restart) {
    return mcp::ToolResult::Failure(
        {.code = ErrorCode::kFailedPrecondition,
         .message = "reload is served by the supervisor of `mcp`; this worker cannot restart "
                    "itself"});
  }
  const Expected<services::BuildResult> build = services::RunBuild(service.Config().build);
  if (!build) {
    return mcp::ToolResult::Failure(build.error());
  }
  if (!build->built) {
    // The running storybook stays; the diagnostics say what to fix.
    return mcp::ToolResult{.structured = BuildJson(*build, false), .is_error = true};
  }
  if (const Expected<void> restarted = restart(); !restarted) {
    return mcp::ToolResult::Failure(
        {.code = restarted.error().code,
         .message = "The build succeeded, but the storybook could not be restarted: "
                    + restarted.error().message,
         .context = restarted.error().context});
  }
  return mcp::ToolResult::Success(BuildJson(*build, true));
}

}  // namespace

mcp::Tool ReloadTool(const services::WorkbenchService& service, WorkerRestart restart) {
  return {.name = "reload",
          .title = "Rebuild and reload",
          .description =
              "Runs the project's build (build.command in dearstorybook.json) and, when it "
              "succeeds, restarts this server on the new program, so that changed components "
              "and new stories show. When the build fails, the running storybook stays and the "
              "result lists the compiler's diagnostics (file, line, message) to fix. Call it "
              "after changing C++ source.",
          .output_schema = schemas::ReloadOutput(),
          .annotations = {.read_only = false, .destructive = false, .idempotent = true},
          .handler = [&service, restart = std::move(restart)](const Json& arguments) {
            return Reload(service, restart, arguments);
          }};
}

}  // namespace dsb::mcp_tools
