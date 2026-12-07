#include "line_framing.h"

#include <optional>
#include <utility>

#include "dsb/base/strings.h"

namespace dsb::mcp {

std::optional<ReadResult> LineAssembler::Feed(char byte) {
  if (byte == '\n') {
    return Complete();
  }
  if (oversized_) {
    return std::nullopt;
  }
  // A "\r" right at the limit may still end the line ("\r\n"), which Complete drops; any byte
  // after it is one too many.
  const bool may_end = byte == '\r' && line_.size() == max_line_bytes_;
  if (line_.size() >= max_line_bytes_ && !may_end) {
    oversized_ = true;
    line_ = std::string();  // release the buffer now, not when the line finally ends
    return std::nullopt;
  }
  line_.push_back(byte);
  return std::nullopt;
}

ReadResult LineAssembler::Finish() {
  if (std::optional<ReadResult> last = Complete()) {
    return std::move(last).value();
  }
  return ReadResult{};
}

std::optional<ReadResult> LineAssembler::Complete() {
  if (oversized_) {
    oversized_ = false;
    return ReadResult{.status = ReadStatus::kOversized, .limit = max_line_bytes_};
  }
  if (!line_.empty() && line_.back() == '\r') {
    line_.pop_back();
  }
  if (Trim(line_).empty()) {
    line_.clear();
    return std::nullopt;
  }
  ReadResult result{.status = ReadStatus::kLine, .line = std::move(line_)};
  line_.clear();
  return result;
}

Expected<void> CheckOutboundLine(std::string_view line) {
  if (line.find_first_of("\r\n") != std::string_view::npos) {
    return MakeError(ErrorCode::kInvalidArgument,
                     "A protocol line must not contain line breaks; serialize it on one line");
  }
  return {};
}

}  // namespace dsb::mcp
