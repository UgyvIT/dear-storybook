#pragma once

#include <format>
#include <string>
#include <vector>

#include "dsb/mcp/transport.h"

namespace dsb::mcp::testing {

/// Reads `transport` until kEnd and describes each result: the line itself, or
/// "<oversized N>" for a discarded line over the limit N.
inline std::vector<std::string> ReadAll(Transport& transport) {
  std::vector<std::string> results;
  for (ReadResult read = transport.Read(); read.status != ReadStatus::kEnd;
       read = transport.Read()) {
    if (read.status == ReadStatus::kOversized) {
      results.push_back(std::format("<oversized {}>", read.limit));
    } else {
      results.push_back(read.line);
    }
  }
  return results;
}

}  // namespace dsb::mcp::testing
