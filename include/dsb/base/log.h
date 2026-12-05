#pragma once

#include <atomic>
#include <format>
#include <iosfwd>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace dsb {

/// Severity of a log record, in increasing order.
enum class LogLevel { kTrace, kDebug, kInfo, kWarn, kError };

/// "trace", "debug", "info", "warn" or "error".
[[nodiscard]] std::string_view LogLevelName(LogLevel level) noexcept;

/// Parses a level name as printed by LogLevelName (case-insensitive; "warning" is accepted).
[[nodiscard]] std::optional<LogLevel> ParseLogLevel(std::string_view name) noexcept;

/// One log message. The views are only valid during LogSink::Write.
struct LogRecord {
  LogLevel level = LogLevel::kInfo;
  std::string_view category{};  ///< Subsystem, e.g. "mcp", "harness", "cli".
  std::string_view message{};
};

/// Destination of log records. Implementations must be thread-safe if shared across threads;
/// the Logger already serializes calls to Write.
class LogSink {
 public:
  LogSink() = default;
  LogSink(const LogSink&) = delete;
  LogSink& operator=(const LogSink&) = delete;
  LogSink(LogSink&&) = delete;
  LogSink& operator=(LogSink&&) = delete;
  virtual ~LogSink() = default;

  virtual void Write(const LogRecord& record) = 0;
};

/// "[level] category: message\n" ("[level] message\n" without a category): the line the text
/// sinks write.
[[nodiscard]] std::string FormatLogLine(const LogRecord& record);

/// Writes FormatLogLine lines to stderr. stdout is reserved for command output and MCP protocol
/// messages, so logging never goes there.
class StderrLogSink final : public LogSink {
 public:
  void Write(const LogRecord& record) override;
};

/// Writes FormatLogLine lines to a stream, flushing each: for a front end that was given its
/// error stream rather than owning stderr, as the command line is in tests. The stream must
/// outlive the sink.
class StreamLogSink final : public LogSink {
 public:
  explicit StreamLogSink(std::ostream& out) : out_(&out) {}
  void Write(const LogRecord& record) override;

 private:
  std::ostream* out_;
};

/// Process-wide logger with a level threshold and a replaceable sink.
class Logger {
 public:
  [[nodiscard]] static Logger& Global();

  Logger();

  void SetLevel(LogLevel level) noexcept { level_.store(level, std::memory_order_relaxed); }
  [[nodiscard]] LogLevel Level() const noexcept { return level_.load(std::memory_order_relaxed); }
  [[nodiscard]] bool IsEnabled(LogLevel level) const noexcept { return level >= Level(); }

  /// Installs `sink` (null restores the stderr sink) and returns the previous sink.
  std::shared_ptr<LogSink> SetSink(std::shared_ptr<LogSink> sink);

  /// Forwards a record to the sink if `level` passes the threshold.
  void Write(LogLevel level, std::string_view category, std::string_view message);

 private:
  std::atomic<LogLevel> level_{LogLevel::kInfo};
  std::mutex mutex_;
  std::shared_ptr<LogSink> sink_;
};

/// Installs a sink for the lifetime of the object and restores the previous one afterwards.
class ScopedLogSink {
 public:
  explicit ScopedLogSink(std::shared_ptr<LogSink> sink)
      : previous_(Logger::Global().SetSink(std::move(sink))) {}
  ScopedLogSink(const ScopedLogSink&) = delete;
  ScopedLogSink& operator=(const ScopedLogSink&) = delete;
  ScopedLogSink(ScopedLogSink&&) = delete;
  ScopedLogSink& operator=(ScopedLogSink&&) = delete;
  ~ScopedLogSink() { Logger::Global().SetSink(std::move(previous_)); }

 private:
  std::shared_ptr<LogSink> previous_;
};

/// Formats and logs a message through the global logger; formatting is skipped when the level
/// is disabled.
template <class... Args>
void Log(LogLevel level, std::string_view category, std::format_string<Args...> format,
         Args&&... args) {
  Logger& logger = Logger::Global();
  if (logger.IsEnabled(level)) {
    logger.Write(level, category, std::format(format, std::forward<Args>(args)...));
  }
}

template <class... Args>
void LogDebug(std::string_view category, std::format_string<Args...> format, Args&&... args) {
  Log(LogLevel::kDebug, category, format, std::forward<Args>(args)...);
}

template <class... Args>
void LogInfo(std::string_view category, std::format_string<Args...> format, Args&&... args) {
  Log(LogLevel::kInfo, category, format, std::forward<Args>(args)...);
}

template <class... Args>
void LogWarn(std::string_view category, std::format_string<Args...> format, Args&&... args) {
  Log(LogLevel::kWarn, category, format, std::forward<Args>(args)...);
}

template <class... Args>
void LogError(std::string_view category, std::format_string<Args...> format, Args&&... args) {
  Log(LogLevel::kError, category, format, std::forward<Args>(args)...);
}

}  // namespace dsb
