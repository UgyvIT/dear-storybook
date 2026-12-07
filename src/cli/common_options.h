#pragma once

#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"

#include "command_context.h"

namespace CLI {  // NOLINT(readability-identifier-naming): CLI11's namespace
class App;
class Validator;
}  // namespace CLI

namespace dsb::cli {

/// For options that name a file or directory: refuses an empty value, which would read as the
/// option not given, such as --config "$CFG" with CFG unset.
[[nodiscard]] CLI::Validator NonEmptyPath();

/// Options shared by the commands that draw a story (shot, later gui and test).
struct StorySetupOptions {
  std::string* mode = nullptr;
  std::string* args = nullptr;
  std::string* state = nullptr;
  std::string* viewport = nullptr;
  std::string* background = nullptr;
};

/// Adds --mode, --args, --state, --viewport and --background, writing into `options`.
void AddStorySetupOptions(CLI::App& command, const StorySetupOptions& options);

/// The value of --args: JSON text, or "@path" naming a JSON file (relative to the working
/// directory). Empty text is null: the story's own args. Invalid JSON is a kParse error that
/// names where it is.
[[nodiscard]] Expected<Json> ReadArgsOption(std::string_view text, const CommandContext& context);

}  // namespace dsb::cli
