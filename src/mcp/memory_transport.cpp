#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/mcp/transport.h"

#include "line_framing.h"

namespace dsb::mcp {

MemoryTransport::MemoryTransport(std::size_t max_line_bytes) : max_line_bytes_(max_line_bytes) {}

void MemoryTransport::PushInput(std::string_view bytes) {
  if (position_ == input_.size()) {  // everything read so far: start over instead of growing
    input_.clear();
    position_ = 0;
  }
  input_.append(bytes);
}

void MemoryTransport::PushLine(std::string_view line) {
  PushInput(line);
  PushInput("\n");
}

ReadResult MemoryTransport::Read() {
  return ReadFramedLine(
      [this]() -> std::optional<char> {
        if (position_ == input_.size()) {
          return std::nullopt;
        }
        return input_[position_++];
      },
      max_line_bytes_);
}

Expected<void> MemoryTransport::Write(std::string_view line) {
  if (Expected<void> valid = CheckOutboundLine(line); !valid) {
    return valid;
  }
  output_.emplace_back(line);
  return {};
}

std::vector<std::string> MemoryTransport::TakeOutput() {
  return std::exchange(output_, {});
}

}  // namespace dsb::mcp
