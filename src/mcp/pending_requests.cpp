#include "pending_requests.h"

#include <cstdint>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

namespace dsb::mcp {

void PendingRequests::Add(Request request) {
  std::string key = request.id.dump();
  by_id_.insert_or_assign(std::move(key), std::move(request));
}

const PendingRequests::Request* PendingRequests::Find(const Json& id) const {
  const auto found = by_id_.find(id.dump());
  return found == by_id_.end() ? nullptr : &found->second;
}

bool PendingRequests::Answer(const Json& id, std::uint64_t generation) {
  const auto found = by_id_.find(id.dump());
  if (found == by_id_.end() || found->second.generation != generation) {
    return false;
  }
  by_id_.erase(found);
  return true;
}

std::vector<PendingRequests::Request> PendingRequests::TakeAll(std::uint64_t generation) {
  std::vector<Request> taken;
  for (auto it = by_id_.begin(); it != by_id_.end();) {
    if (it->second.generation == generation) {
      taken.push_back(std::move(it->second));
      it = by_id_.erase(it);
    } else {
      ++it;
    }
  }
  return taken;
}

}  // namespace dsb::mcp
