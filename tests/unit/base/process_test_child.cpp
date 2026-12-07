// The program the process tests start, so that they need no shell and behave alike on every
// platform. The first argument picks what it does:
//
//   echo            copies stdin to stdout line by line, flushing after each line
//   exit <code>     exits with <code>
//   stderr <text>   writes <text> to stderr
//   args ...        writes each further argument on a line of its own
//   flood <bytes>   writes <bytes> bytes to stdout and as many to stderr, interleaved
//   lines           writes "one\r\ntwo\nthree", the last line without a newline
//   sleep <ms>      sleeps for <ms> milliseconds
//   touch <path>    creates the file <path>
//   terminate       ends itself with SIGTERM, which leaves no core dump

#include <algorithm>
#include <charconv>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <span>
#include <string>
#include <string_view>
#include <thread>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {

// `text` as a number; 0 when it is not one.
long Number(const std::string& text) {
  long value = 0;
  std::from_chars(text.data(), text.data() + text.size(), value);
  return value;
}

int Flood(long bytes) {
  const std::string chunk(4096, 'x');
  for (long written = 0; written < bytes; written += static_cast<long>(chunk.size())) {
    const auto size = static_cast<std::size_t>(std::min<long>(bytes - written, 4096));
    std::fwrite(chunk.data(), 1, size, stdout);
    std::fwrite(chunk.data(), 1, size, stderr);
  }
  return 0;
}

int Run(std::span<char*> args) {
  const std::string_view command = args.empty() ? "" : args[0];
  const std::string operand = args.size() > 1 ? args[1] : "";
  if (command == "echo") {
    for (std::string line; std::getline(std::cin, line);) {
      std::cout << line << '\n' << std::flush;
    }
    return 0;
  }
  if (command == "exit") {
    return static_cast<int>(Number(operand));
  }
  if (command == "stderr") {
    std::cerr << operand;
    return 0;
  }
  if (command == "args") {
    for (const char* arg : args.subspan(1)) {
      std::cout << arg << '\n';
    }
    return 0;
  }
  if (command == "flood") {
    return Flood(Number(operand));
  }
  if (command == "lines") {
    std::cout << "one\r\ntwo\nthree";
    return 0;
  }
  if (command == "sleep") {
    std::this_thread::sleep_for(std::chrono::milliseconds(Number(operand)));
    return 0;
  }
  if (command == "touch") {
    std::ofstream(operand) << "touched";
    return 0;
  }
  if (command == "terminate") {
    // An ignored SIGTERM outlives exec (under nohup, say), and raise would return.
    std::signal(SIGTERM, SIG_DFL);
    std::raise(SIGTERM);
    std::cerr << "SIGTERM did not end the child\n";
    return 3;
  }
  std::cerr << "unknown command '" << command << "'\n";
  return 2;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
  _setmode(_fileno(stdin), _O_BINARY);
  _setmode(_fileno(stdout), _O_BINARY);
#endif
  return Run(std::span<char*>(argv, static_cast<std::size_t>(argc)).subspan(1));
}
