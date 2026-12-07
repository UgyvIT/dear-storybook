#pragma once

// What the command line asked for: plain data that the parser fills and the commands read.

#include <string>
#include <variant>
#include <vector>

#include "dsb/core/mode_matrix.h"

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

/// `docs <component-id> [-o FILE]`
struct DocsCommand {
  std::string id{};
  std::string output{};  ///< Empty or "-": stdout.

  bool operator==(const DocsCommand&) const = default;
};

/// `shot <story-id> [--mode M] [--args JSON|@file] [--state S] [--viewport V]
/// [--background ZONE] [-o FILE.png] [--metrics FILE.json]`
struct ShotCommand {
  std::string story{};
  std::string mode{};
  std::string args{};  ///< JSON text, or @file; read when the command runs.
  std::string state{};
  std::string viewport{};
  std::string background{};
  std::string output{};   ///< Empty: <story-id>.png in the working directory.
  std::string metrics{};  ///< Empty: no metrics file.

  bool operator==(const ShotCommand&) const = default;
};

/// `test [--filter GLOB] [--modes EXPR]... [--theme L] [--accent L] [--density L] [--locale L]
/// [--scale L] [--viewport L] [--kinds smoke,snapshot] [--update-baselines] [--fail-fast]
/// [--junit FILE] [--html DIR] [--out DIR] [--json]`
struct TestCommand {
  std::string filter{};
  std::vector<std::string> modes{};  ///< Mode matrix expressions, one per --modes.
  ModeAxisLists axes{};
  std::vector<std::string> kinds{};  ///< "smoke", "snapshot"; empty: both.
  bool update_baselines = false;
  bool fail_fast = false;
  std::string junit{};  ///< Empty: no JUnit report.
  std::string html{};   ///< Empty: no HTML report.
  std::string out{};    ///< Evidence images; empty: the config's outputDir.
  bool json = false;    ///< Print the run as JSON instead of a line per case.

  bool operator==(const TestCommand&) const = default;
};

/// `mcp [--allow-write]`
struct McpCommand {
  bool allow_write = false;    ///< Offer the tools that write files.
  bool no_supervisor = false;  ///< Serve in this process: no reload, no crash recovery.
  bool worker = false;         ///< Hidden: serve as the supervisor's worker.

  bool operator==(const McpCommand&) const = default;
};

/// `gui [--story STORY] [--mode M] [--args JSON|@file]`, plus the hidden
/// `--quit-after-frames N` for smoke tests.
struct GuiCommand {
  std::string story{};  ///< Empty: the one open when the workbench last closed, else the first.
  std::string mode{};
  std::string args{};  ///< JSON text, or @file; read when the command runs.
  int quit_after_frames = 0;
  bool operator==(const GuiCommand&) const = default;
};

/// `screenshot-ui [--story STORY] [--mode M] [--args JSON|@file] [--size WxH]
/// [--theme dark|light] [--scale F] -o FILE.png`: hidden, a developer aid.
struct ScreenshotUiCommand {
  std::string story{};  ///< Empty: the first story.
  std::string mode{};   ///< Empty: the default mode.
  std::string args{};
  std::string size = "1440x900";
  std::string theme = "dark";
  float scale = 1.0F;
  std::string output{};
  bool operator==(const ScreenshotUiCommand&) const = default;
};

using Command = std::variant<ListCommand, SchemaCommand, DocsCommand, ShotCommand, TestCommand,
                             McpCommand, GuiCommand, ScreenshotUiCommand>;

/// A parsed command line.
struct CommandLine {
  GlobalOptions global{};
  Command command{};

  bool operator==(const CommandLine&) const = default;
};

}  // namespace dsb::cli
