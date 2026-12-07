#pragma once

// A client for supervisor tests: a transport that the test feeds while the supervisor runs on
// its own thread, and that waits for the replies to arrive; and what the tests share besides.

#include <chrono>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"
#include "dsb/base/log.h"
#include "dsb/mcp/server.h"
#include "dsb/mcp/supervisor.h"
#include "dsb/mcp/tool.h"
#include "dsb/mcp/transport.h"

#include "line_framing.h"

namespace dsb::mcp::testing {

class QueueTransport final : public Transport {
 public:
  void Send(std::string line) {
    {
      const std::scoped_lock lock(mutex_);
      inbox_.push_back(std::move(line));
    }
    changed_.notify_all();
  }

  void Close() {
    {
      const std::scoped_lock lock(mutex_);
      closed_ = true;
    }
    changed_.notify_all();
  }

  [[nodiscard]] ReadResult Read() override {
    std::unique_lock lock(mutex_);
    changed_.wait(lock, [this] { return !inbox_.empty() || closed_; });
    if (inbox_.empty()) {
      return ReadResult{};
    }
    ReadResult read{.status = ReadStatus::kLine, .line = std::move(inbox_.front())};
    inbox_.pop_front();
    return read;
  }

  // Refuses a line with a line break inside, as the stdio and memory transports do.
  [[nodiscard]] Expected<void> Write(std::string_view line) override {
    if (Expected<void> valid = CheckOutboundLine(line); !valid) {
      return valid;
    }
    {
      const std::scoped_lock lock(mutex_);
      written_.emplace_back(line);
    }
    changed_.notify_all();
    return {};
  }

  /// The reply to request `id`, waiting for it up to 20 s; null if none came. A reply has a
  /// result or an error: a notification, which has no id, is not the reply to a null id.
  [[nodiscard]] Json ReplyTo(const Json& id) {
    std::unique_lock lock(mutex_);
    Json found;
    changed_.wait_for(lock, std::chrono::seconds(20), [&] {
      for (const std::string& line : written_) {
        Json message = Json::parse(line, nullptr, /*allow_exceptions=*/false);
        if (message.is_object() && (message.contains("result") || message.contains("error"))
            && message.value("id", Json()) == id) {
          found = std::move(message);
          return true;
        }
      }
      return false;
    });
    return found;
  }

  [[nodiscard]] std::vector<std::string> Written() {
    const std::scoped_lock lock(mutex_);
    return written_;
  }

 private:
  std::mutex mutex_;
  std::condition_variable changed_;
  std::deque<std::string> inbox_;
  bool closed_ = false;
  std::vector<std::string> written_;
};

/// A supervisor serving a QueueTransport on a thread, until the client closes it.
class RunningSupervisor {
 public:
  explicit RunningSupervisor(Supervisor& supervisor)
      : thread_([this, &supervisor] { served_ = supervisor.Run(client_); }) {}
  RunningSupervisor(const RunningSupervisor&) = delete;
  RunningSupervisor& operator=(const RunningSupervisor&) = delete;
  RunningSupervisor(RunningSupervisor&&) = delete;
  RunningSupervisor& operator=(RunningSupervisor&&) = delete;
  ~RunningSupervisor() { Stop(); }

  /// Sends request `id` and waits for its reply.
  Json Request(int id, std::string_view method, Json params = Json::object()) {
    client_.Send(
        Json{{"jsonrpc", "2.0"}, {"id", id}, {"method", method}, {"params", params}}.dump());
    return client_.ReplyTo(id);
  }

  Json Call(int id, std::string_view tool) {
    return Request(id, "tools/call", {{"name", tool}, {"arguments", Json::object()}});
  }

  /// Ends the client's input and waits until the supervisor has stopped.
  void Stop() {
    client_.Close();
    if (thread_.joinable()) {
      thread_.join();
    }
  }

  [[nodiscard]] QueueTransport& Client() { return client_; }
  [[nodiscard]] const Expected<void>& Served() const { return served_; }

 private:
  QueueTransport client_;
  Expected<void> served_;
  std::thread thread_;  // last: it uses the members above
};

/// Runs the stand-in worker (fake_worker.cpp), stopping it within `stop_timeout`.
inline SupervisorOptions Options(
    std::chrono::milliseconds stop_timeout = std::chrono::seconds(20)) {
  return {.worker = {.program = DSB_MCP_FAKE_WORKER}, .stop_timeout = stop_timeout};
}

inline ServerInfo Info() {
  return {.name = "supervisor-test", .version = "1"};
}

inline std::string ErrorMessage(const Json& reply) {
  EXPECT_TRUE(reply.contains("error")) << reply.dump();
  return reply.value("error", Json::object()).value("message", "");
}

inline bool Contains(const std::string& text, std::string_view part) {
  return text.find(part) != std::string::npos;
}

/// A tool run by the supervisor that replaces the worker, as reload does after a build.
inline Tool RestartTool(Supervisor& supervisor) {
  return {.name = "restart", .handler = [&supervisor](const Json& /*arguments*/) {
            if (Expected<void> restarted = supervisor.RestartWorker(); !restarted) {
              throw ToolError(restarted.error());
            }
            return ToolResult::Success({{"restarted", true}});
          }};
}

/// Collects log records while it lives.
class LogCapture {
 public:
  struct Record {
    LogLevel level;
    std::string category;
    std::string message;
  };

  LogCapture() : sink_(std::make_shared<Sink>()), scope_(sink_) {}

  [[nodiscard]] std::vector<Record> Records() const {
    const std::scoped_lock lock(sink_->mutex);
    return sink_->records;
  }

 private:
  struct Sink final : LogSink {
    void Write(const LogRecord& record) override {
      const std::scoped_lock lock(mutex);
      records.push_back({record.level, std::string(record.category), std::string(record.message)});
    }
    mutable std::mutex mutex;
    std::vector<Record> records;
  };

  std::shared_ptr<Sink> sink_;
  ScopedLogSink scope_;
};

}  // namespace dsb::mcp::testing
