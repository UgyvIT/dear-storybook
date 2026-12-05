#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "dsb/base/log.h"

namespace dsb::services {

/// The number of log levels, kTrace to kError.
inline constexpr std::size_t kLogLevelCount = 5;

/// One diagnostic message the workbench logged.
struct LogItem {
  std::uint64_t sequence = 0;  ///< 1 for the first message stored; never reused.
  LogLevel level = LogLevel::kInfo;
  std::string category{};  ///< "mcp", "harness", ...
  std::string message{};

  bool operator==(const LogItem&) const = default;
};

/// Which stored messages to return.
struct LogsQuery {
  std::size_t limit = 50;                 ///< The most recent this many, at most.
  LogLevel min_level = LogLevel::kTrace;  ///< Only messages at this level or above.
};

struct LogsResult {
  std::vector<LogItem> entries{};  ///< Oldest first.
  /// Messages at the query's level that were pushed out of the store by newer ones, so the
  /// reader knows the history is incomplete. Messages beyond the limit do not count.
  std::uint64_t dropped = 0;
};

/// The most recent diagnostic messages of the process, for the agents and people who cannot
/// see its stderr: MCP clients start the server with stderr hidden, and the GUI has no
/// console. Install it as the global log sink (ScopedLogSink); it keeps the last `capacity`
/// messages and passes every message on to `next` (usually the previous sink), so stderr
/// still shows them. Thread-safe.
class LogStore final : public LogSink {
 public:
  explicit LogStore(std::size_t capacity = kDefaultCapacity, std::shared_ptr<LogSink> next = {});

  static constexpr std::size_t kDefaultCapacity = 1000;

  void Write(const LogRecord& record) override;

  /// The stored messages that match `query`.
  [[nodiscard]] LogsResult Recent(const LogsQuery& query) const;

 private:
  mutable std::mutex mutex_;
  std::deque<LogItem> items_;
  std::size_t capacity_;
  std::uint64_t next_sequence_ = 1;
  std::array<std::uint64_t, kLogLevelCount> dropped_{};  // pushed out, by level
  std::shared_ptr<LogSink> next_;
};

}  // namespace dsb::services
