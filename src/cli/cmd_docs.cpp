// `docs`: the Markdown reference of a component.

#include <memory>

#include <CLI/CLI.hpp>

#include "cli_output.h"
#include "command_set.h"
#include "common_options.h"

namespace dsb::cli {

void AddDocsCommand(CLI::App& root, CommandLine& line) {
  auto command = std::make_shared<DocsCommand>();
  CLI::App* docs = root.add_subcommand("docs", "Print a component's reference as Markdown");
  docs->add_option("id", command->id, "A component id or title")->required()->type_name("ID");
  docs->add_option("-o,--output", command->output, "Write to a file instead of stdout")
      ->type_name("FILE")
      ->check(NonEmptyPath());
  docs->final_callback([&line, command] { line.command = *command; });
}

int RunDocsCommand(const DocsCommand& command, const CommandContext& context) {
  const Expected<std::string> docs = context.service->ComponentDocs(command.id);
  if (!docs) {
    return Fail(docs.error(), context);
  }
  if (Expected<void> written = WriteText(command.output, *docs, context); !written) {
    return Fail(written.error(), context);
  }
  return 0;
}

}  // namespace dsb::cli
