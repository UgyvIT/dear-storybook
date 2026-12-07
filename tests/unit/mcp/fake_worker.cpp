// A stand-in MCP worker for the supervisor tests. It answers each request with what it saw,
// logs to stderr as the real server does, and misbehaves when a tool asks it to:
//   crash   logs, prints "boom: something broke" and exits with 70 without answering
//   slow    answers after 300 ms
//   hang    never answers
//   stray   prints a progress line with a carriage return inside, as a story might, then answers
// Every result is {"pid", "method", "tool", "initialized", "initializes", "notified"}: whether an
// initialize request came before, how many did, and how many initialized notifications.

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>
#include <thread>

#include <nlohmann/json.hpp>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace {

int ProcessId() {
#ifdef _WIN32
  return _getpid();
#else
  return static_cast<int>(getpid());
#endif
}

}  // namespace

int main() {
  int initializes = 0;
  int notified = 0;
  std::cerr << "[info] fake: ready\n" << std::flush;
  for (std::string line; std::getline(std::cin, line);) {
    const nlohmann::json message = nlohmann::json::parse(line, nullptr, /*allow_exceptions=*/false);
    if (!message.is_object() || !message.contains("method")) {
      continue;
    }
    const std::string method = message.value("method", "");
    if (!message.contains("id")) {
      std::cerr << "[debug] fake: notified " << method << '\n' << std::flush;
      notified += method == "notifications/initialized" ? 1 : 0;
      continue;
    }
    const std::string tool =
        method == "tools/call" ? message.value("params", nlohmann::json::object()).value("name", "")
                               : "";
    initializes += method == "initialize" ? 1 : 0;
    if (tool == "crash") {
      std::cerr << "[warn] fake: about to crash\nboom: something broke\n" << std::flush;
      std::_Exit(70);
    }
    if (tool == "slow") {
      std::this_thread::sleep_for(std::chrono::milliseconds(300));
    } else if (tool == "hang") {
      std::this_thread::sleep_for(std::chrono::hours(1));
    } else if (tool == "stray") {
      std::cout << "50%\r60%\n" << std::flush;
    }
    const nlohmann::json reply = {{"jsonrpc", "2.0"},
                                  {"id", message["id"]},
                                  {"result",
                                   {{"pid", ProcessId()},
                                    {"method", method},
                                    {"tool", tool},
                                    {"initialized", initializes > 0},
                                    {"initializes", initializes},
                                    {"notified", notified}}}};
    std::cout << reply.dump() << '\n' << std::flush;
  }
  std::cerr << "[info] fake: bye\n";
  return 0;
}
