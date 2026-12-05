#pragma once

// What the command line asked for: plain data that the parser fills and the commands read.

#include <string>
#include <variant>

namespace dsb::cli {

/// Options every command accepts.
struct GlobalOptions {
  std::string config{};     ///< --config FILE
  std::string snapshots{};  ///< --snapshots DIR, overriding the config's snapshotDir
  std::string log_level{};  ///< --log-level L; empty keeps the default

  bool operator==(const GlobalOptions&) const = default;
};

/// `list [--filter GLOB] [--components] [--json]`
struct ListCommand {
  std::string filter{};
  bool components = false;
  bool json = false;

  bool operator==(const ListCommand&) const = default;
};

/// `schema <component-or-story-id> [-o FILE]`
struct SchemaCommand {
  std::string id{};
  std::string output{};  ///< Empty or "-": stdout.

  bool operator==(const SchemaCommand&) const = default;
};

using Command = std::variant<ListCommand, SchemaCommand>;

/// A parsed command line.
struct CommandLine {
  GlobalOptions global{};
  Command command{};

  bool operator==(const CommandLine&) const = default;
};

}  // namespace dsb::cli
