#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/json.h"

namespace dsb::mcp {

/// The client's requests a worker was sent and has not answered, by id: the supervisor passes on
/// the replies to them, refuses a new request with the id of one, and answers those a worker
/// leaves behind when it exits. Not thread-safe: the supervisor's mutex guards it.
class PendingRequests {
 public:
  struct Request {
    Json id;
    std::string what;              ///< The request in words, such as "tools/call render".
    std::uint64_t generation = 0;  ///< The worker it went to.
  };

  void Add(Request request);
  /// The request waiting with `id`, or null.
  [[nodiscard]] const Request* Find(const Json& id) const;
  /// Takes the request with `id` if worker `generation` was serving it: false for a reply that
  /// answers nothing waiting, such as one from a worker stopped since.
  [[nodiscard]] bool Answer(const Json& id, std::uint64_t generation);
  /// Takes every request worker `generation` was serving, in the order of their ids' JSON.
  [[nodiscard]] std::vector<Request> TakeAll(std::uint64_t generation);

 private:
  std::map<std::string, Request> by_id_;  // by the id's JSON text
};

}  // namespace dsb::mcp
