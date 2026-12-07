#pragma once

#include <mutex>
#include <optional>
#include <string_view>

#include "dsb/base/expected.h"
#include "dsb/mcp/transport.h"

namespace dsb::mcp {

/// The supervisor's lines to its client, written whole from any thread while a client is
/// attached. The first write that fails ends writing: the client is gone, and the failure is
/// kept for Detach.
class ClientWriter {
 public:
  void Attach(Transport& client);
  /// Lets go of the client; returns the write failure, if there was one.
  [[nodiscard]] std::optional<Error> Detach();
  /// Writes `line` unless no client is attached or a write has failed.
  void Write(std::string_view line);
  [[nodiscard]] bool Failed() const;

 private:
  mutable std::mutex mutex_;  // guards what follows
  Transport* client_ = nullptr;
  std::optional<Error> failure_;
};

}  // namespace dsb::mcp
