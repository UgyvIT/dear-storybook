// `schema`: the JSON Schema of a component's or a story's args.

#include <memory>

#include <CLI/CLI.hpp>
#include <nlohmann/json.hpp>

#include "dsb/base/json.h"

#include "cli_output.h"
#include "command_set.h"
#include "common_options.h"

namespace dsb::cli {

void AddSchemaCommand(CLI::App& root, CommandLine& line) {
  auto command = std::make_shared<SchemaCommand>();
  CLI::App* schema = root.add_subcommand("schema", "Print the JSON Schema of the args");
  schema->add_option("id", command->id, "A component id or title, or a story id")
      ->required()
      ->type_name("ID");
  schema->add_option("-o,--output", command->output, "Write to a file instead of stdout")
      ->type_name("FILE")
      ->check(NonEmptyPath());
  schema->final_callback([&line, command] { line.command = *command; });
}

int RunSchemaCommand(const SchemaCommand& command, const CommandContext& context) {
  const Expected<Json> schema = context.service->Schema(command.id);
  if (!schema) {
    return Fail(schema.error(), context);
  }
  if (Expected<void> written = WriteText(command.output, DumpJsonPretty(*schema), context);
      !written) {
    return Fail(written.error(), context);
  }
  return 0;
}

}  // namespace dsb::cli
