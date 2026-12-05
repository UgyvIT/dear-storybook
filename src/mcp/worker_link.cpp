#include "worker_link.h"

#include <utility>

namespace dsb::mcp {
namespace {

// How often the reader looks for a stop request while the worker is quiet.
constexpr auto kReadPoll = std::chrono::milliseconds(200);
// How long a worker that closed stdout gets to exit before it is reported as hanging.
constexpr auto kExitWait = std::chrono::seconds(2);

void Relay(std::string_view line) {
  if (line.empty()) {
    return;
  }
  const RelayedLogLine relayed = ParseWorkerLogLine(line);
  Logger::Global().Write(relayed.level, relayed.category, relayed.message);
}

}  // namespace

RelayedLogLine ParseWorkerLogLine(std::string_view line) {
  RelayedLogLine verbatim{
      .level = LogLevel::kWarn, .category = "worker", .message = std::string(line)};
  const std::size_t close = line.find("] ");
  if (!line.starts_with('[') || close == std::string_view::npos) {
    return verbatim;
  }
  const std::optional<LogLevel> level = ParseLogLevel(line.substr(1, close - 1));
  if (!level) {
    return verbatim;
  }
  std::string_view rest = line.substr(close + 2);
  const std::size_t colon = rest.find(": ");
  std::string_view category;
  if (colon != std::string_view::npos && colon > 0
      && rest.substr(0, colon).find(' ') == std::string_view::npos) {
    category = rest.substr(0, colon);
    rest.remove_prefix(colon + 2);
  }
  return {.level = *level, .category = std::string(category), .message = std::string(rest)};
}

Expected<std::unique_ptr<WorkerLink>> WorkerLink::Start(const ProcessSpec& spec,
                                                        LineHandler on_line, ExitHandler on_exit) {
  Expected<ChildProcess> child = ChildProcess::Spawn(spec, Relay);
  if (!child) {
    return Unexpected(std::move(child).error());
  }
  auto link = std::make_unique<WorkerLink>(Key{}, std::move(child).value());
  WorkerLink* const self = link.get();
  link->reader_ = std::jthread([self, on_line = std::move(on_line),
                                on_exit = std::move(on_exit)](const std::stop_token& stop) {
    while (true) {
      LineRead read = self->child_.ReadLine(kReadPoll);
      if (read.status == LineRead::Status::kLine) {
        on_line(read.line);
      } else if (read.status == LineRead::Status::kClosed || stop.stop_requested()) {
        break;
      }
    }
    const std::optional<int> code = self->child_.Wait(kExitWait);
    on_exit(WorkerExit{.exit_code = code, .error_tail = self->child_.ErrorTail()});
  });
  return link;
}

WorkerLink::~WorkerLink() {
  child_.Kill();  // closes stdout, so the reader hands over the rest and reports the exit
  reader_.request_stop();
  if (reader_.joinable()) {
    reader_.join();
  }
}

}  // namespace dsb::mcp
