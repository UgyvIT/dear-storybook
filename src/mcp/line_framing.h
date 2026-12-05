#pragma once

// The framing rules every transport shares (see transport.h), independent of where the bytes
// come from.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/expected.h"
#include "dsb/mcp/transport.h"

namespace dsb::mcp {

/// Assembles incoming bytes into lines. Memory stays bounded by the limit: the bytes of an
/// oversized line are dropped as they arrive.
class LineAssembler {
 public:
  explicit LineAssembler(std::size_t max_line_bytes) : max_line_bytes_(max_line_bytes) {}

  /// Consumes one byte. Returns the line, or the oversize report, that `byte` completes;
  /// blank lines complete nothing.
  [[nodiscard]] std::optional<ReadResult> Feed(char byte);

  /// Ends the input: the unterminated last line, if it is not blank, otherwise kEnd.
  [[nodiscard]] ReadResult Finish();

 private:
  [[nodiscard]] std::optional<ReadResult> Complete();

  std::size_t max_line_bytes_;
  std::string line_;
  bool oversized_ = false;
};

/// Reads one framed line from `next_byte`, a callable returning the next input byte as
/// std::optional<char> (nullopt at the end of the input).
template <class NextByte>
[[nodiscard]] ReadResult ReadFramedLine(NextByte next_byte, std::size_t max_line_bytes) {
  LineAssembler assembler(max_line_bytes);
  while (const std::optional<char> byte = next_byte()) {
    if (std::optional<ReadResult> result = assembler.Feed(*byte)) {
      return std::move(result).value();
    }
  }
  return assembler.Finish();
}

/// Fails unless `line` can be sent as one line, that is, contains no '\n' or '\r'.
[[nodiscard]] Expected<void> CheckOutboundLine(std::string_view line);

}  // namespace dsb::mcp
