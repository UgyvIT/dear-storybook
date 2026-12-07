// run_tests: the smoke and snapshot tests, with pictures of the failures.

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/services/dto_json.h"

#include "schemas.h"
#include "test_arguments.h"
#include "test_images.h"
#include "tools.h"

namespace dsb::mcp_tools {
namespace {

using snapshot::TestKind;

constexpr std::array<std::string_view, 6> kArguments{"filter",   "kinds",         "modes",
                                                     "failFast", "includePassed", "maxImages"};

struct RunTestsRequest {
  services::TestParams params{};
  bool include_passed = false;
  std::size_t max_images = kDefaultTestImages;
};

Expected<std::vector<TestKind>> ReadKinds(const JsonObjectReader& reader) {
  Expected<std::vector<std::string>> names = reader.StringArray("kinds");
  if (!names) {
    return Unexpected(std::move(names).error());
  }
  constexpr std::array kKinds{TestKind::kSmoke, TestKind::kSnapshot};
  const auto named = [&names](TestKind kind) {
    return std::ranges::find(*names, snapshot::TestKindName(kind)) != names->end();
  };
  // Every name must be a kind; a kind named twice is still that kind, as `test --kinds` takes it.
  for (const std::string& name : *names) {
    if (std::ranges::none_of(
            kKinds, [&name](TestKind kind) { return name == snapshot::TestKindName(kind); })) {
      return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                              .message = "'kinds' may name only smoke and snapshot",
                              .context = reader.PointerTo("kinds")});
    }
  }
  std::vector<TestKind> kinds;
  for (const TestKind kind : kKinds) {
    if (names->empty() || named(kind)) {
      kinds.push_back(kind);
    }
  }
  return kinds;
}

Expected<std::size_t> ReadMaxImages(const JsonObjectReader& reader) {
  const Expected<long long> count = reader.Int("maxImages", kDefaultTestImages);
  if (!count) {
    return Unexpected(count.error());
  }
  if (*count < 0 || *count > kMaxTestImages) {
    return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                            .message = std::format("'maxImages' must be 0 to {}", kMaxTestImages),
                            .context = reader.PointerTo("maxImages")});
  }
  return static_cast<std::size_t>(*count);
}

Expected<RunTestsRequest> ReadRequest(const Json& arguments) {
  const Expected<JsonObjectReader> reader = JsonObjectReader::Strict(arguments, kArguments);
  if (!reader) {
    return Unexpected(reader.error());
  }
  Expected<std::string> filter = reader->String("filter", "");
  if (!filter) {
    return Unexpected(std::move(filter).error());
  }
  Expected<std::vector<TestKind>> kinds = ReadKinds(*reader);
  if (!kinds) {
    return Unexpected(std::move(kinds).error());
  }
  Expected<std::vector<std::string>> modes = reader->StringArray("modes");
  if (!modes) {
    return Unexpected(std::move(modes).error());
  }
  const Expected<bool> fail_fast = reader->Bool("failFast", false);
  if (!fail_fast) {
    return Unexpected(fail_fast.error());
  }
  const Expected<bool> include_passed = reader->Bool("includePassed", false);
  if (!include_passed) {
    return Unexpected(include_passed.error());
  }
  const Expected<std::size_t> max_images = ReadMaxImages(*reader);
  if (!max_images) {
    return Unexpected(max_images.error());
  }
  return RunTestsRequest{.params = {.filter = std::move(filter).value(),
                                    .modes = std::move(modes).value(),
                                    .kinds = std::move(kinds).value(),
                                    .fail_fast = *fail_fast},
                         .include_passed = *include_passed,
                         .max_images = *max_images};
}

// The run as the model sees it: every count, but only the cases asked for.
Json Summary(const snapshot::TestRunResult& result, bool include_passed) {
  Json json = result;
  if (!include_passed) {
    Json problems = Json::array();
    for (const snapshot::TestCaseResult& test : result.cases) {
      if (snapshot::IsProblem(test.status)) {
        problems.push_back(test);
      }
    }
    json["cases"] = std::move(problems);
  }
  return json;
}

std::string Description(const WorkbenchToolOptions& options) {
  const std::string accepting =
      options.allow_write
          ? std::string("accept an intended change with accept_baseline.")
          : std::format("the user accepts intended changes with `{} test --update-baselines`.",
                        options.program);
  return std::format(
      "Runs the smoke tests (the story draws without errors or warnings) and the snapshot tests "
      "(the image matches its baseline) over the stories and modes. Returns the counts and the "
      "failing cases, with pictures of the first failures. Never writes baselines: {}",
      accepting);
}

}  // namespace

mcp::Tool RunTestsTool(const services::WorkbenchService& service,
                       const WorkbenchToolOptions& options) {
  return {.name = "run_tests",
          .title = "Run the tests",
          .description = Description(options),
          .input_schema = schemas::RunTestsInput(),
          .output_schema = schemas::RunTestsOutput(),
          .annotations = {.read_only = true, .idempotent = true},
          .handler = [&service](const Json& arguments) {
            const Expected<RunTestsRequest> request = ReadRequest(arguments);
            if (!request) {
              return mcp::ToolResult::Failure(request.error());
            }
            const Expected<snapshot::TestRunResult> result = service.RunTests(request->params);
            if (!result) {
              return mcp::ToolResult::Failure(result.error());
            }
            return mcp::ToolResult::Success(Summary(*result, request->include_passed),
                                            FailureImages(*result, service, request->max_images));
          }};
}

}  // namespace dsb::mcp_tools
