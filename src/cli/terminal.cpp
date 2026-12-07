#include "terminal.h"

#include <cstdlib>
#include <string_view>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace dsb::cli {
namespace {

std::string_view Environment(const char* name) {
  // Only read at startup, before any other thread exists.
  const char* value = std::getenv(name);  // NOLINT(concurrency-mt-unsafe)
  return value == nullptr ? std::string_view() : std::string_view(value);
}

#ifdef _WIN32
bool StdoutIsColourTerminal() {
  HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
  DWORD mode = 0;
  if (output == INVALID_HANDLE_VALUE || GetConsoleMode(output, &mode) == 0) {
    return false;  // a file, a pipe or no console
  }
  return SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
}
#else
bool StdoutIsColourTerminal() {
  return isatty(STDOUT_FILENO) != 0;
}
#endif

}  // namespace

bool ShouldColour(const TerminalEnvironment& environment) noexcept {
  return environment.is_terminal && environment.no_color.empty() && environment.term != "dumb";
}

bool StdoutWantsColour() {
  const std::string_view no_color = Environment("NO_COLOR");
  const std::string_view term = Environment("TERM");
  // The console mode only changes when colour is wanted at all.
  if (!ShouldColour({.is_terminal = true, .no_color = no_color, .term = term})) {
    return false;
  }
  return StdoutIsColourTerminal();
}

}  // namespace dsb::cli
