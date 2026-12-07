#include "dsb/base/log.h"

#include <cstdio>
#include <memory>
#include <mutex>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/strings.h"

namespace dsb {

std::string_view LogLevelName(LogLevel level) noexcept {
  switch (level) {
    case LogLevel::kTrace:
      return "trace";
    case LogLevel::kDebug:
      return "debug";
    case LogLevel::kInfo:
      return "info";
    case LogLevel::kWarn:
      return "warn";
    case LogLevel::kError:
      return "error";
  }
  return "info";
}

std::optional<LogLevel> ParseLogLevel(std::string_view name) noexcept {
  for (const LogLevel level :
       {LogLevel::kTrace, LogLevel::kDebug, LogLevel::kInfo, LogLevel::kWarn, LogLevel::kError}) {
    if (EqualsIgnoreCaseAscii(name, LogLevelName(level))) {
      return level;
    }
  }
  if (EqualsIgnoreCaseAscii(name, "warning")) {
    return LogLevel::kWarn;
  }
  return std::nullopt;
}

std::string FormatLogLine(const LogRecord& record) {
  std::string line = "[";
  line += LogLevelName(record.level);
  line += "] ";
  if (!record.category.empty()) {
    line += record.category;
    line += ": ";
  }
  line += record.message;
  line += '\n';
  return line;
}

void StderrLogSink::Write(const LogRecord& record) {
  const std::string line = FormatLogLine(record);
  std::fwrite(line.data(), 1, line.size(), stderr);
  std::fflush(stderr);
}

void StreamLogSink::Write(const LogRecord& record) {
  *out_ << FormatLogLine(record) << std::flush;
}

Logger& Logger::Global() {
  static Logger logger;
  return logger;
}

Logger::Logger() : sink_(std::make_shared<StderrLogSink>()) {}

std::shared_ptr<LogSink> Logger::SetSink(std::shared_ptr<LogSink> sink) {
  if (!sink) {
    sink = std::make_shared<StderrLogSink>();
  }
  const std::scoped_lock lock(mutex_);
  std::swap(sink, sink_);
  return sink;
}

void Logger::Write(LogLevel level, std::string_view category, std::string_view message) {
  if (!IsEnabled(level)) {
    return;
  }
  const std::scoped_lock lock(mutex_);
  sink_->Write(LogRecord{level, category, message});
}

}  // namespace dsb
