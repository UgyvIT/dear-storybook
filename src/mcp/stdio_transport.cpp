#include <cstddef>
#include <iostream>
#include <istream>
#include <optional>
#include <ostream>
#include <streambuf>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#include "dsb/mcp/transport.h"

#include "line_framing.h"
#include "protocol_stdout.h"

namespace dsb::mcp {
namespace {

// Without binary mode the Windows C runtime turns "\n" into "\r\n" on output and drops "\r"
// on input; the protocol wants the bytes unchanged.
void UseBinaryStdio() {
#ifdef _WIN32
  _setmode(_fileno(stdin), _O_BINARY);
  _setmode(_fileno(stdout), _O_BINARY);
#endif
}

}  // namespace

StdioTransport::StdioTransport() : StdioTransport(std::cin, std::cout) {
  UseBinaryStdio();
  stdout_ = ProtocolStdout::TakeOver();
  if (stdout_) {
    out_ = &stdout_->Stream();
  }
}

StdioTransport::StdioTransport(std::istream& in, std::ostream& out, std::size_t max_line_bytes)
    : in_(&in), out_(&out), max_line_bytes_(max_line_bytes) {}

StdioTransport::~StdioTransport() = default;

ReadResult StdioTransport::Read() {
  // Byte-wise reads through the stream buffer: the buffer does the batching, and no read ever
  // waits for more than the current line.
  std::streambuf* buffer = in_->rdbuf();
  if (buffer == nullptr) {
    return ReadResult{};
  }
  using Traits = std::char_traits<char>;
  return ReadFramedLine(
      [buffer]() -> std::optional<char> {
        const Traits::int_type next = buffer->sbumpc();
        if (Traits::eq_int_type(next, Traits::eof())) {
          return std::nullopt;
        }
        return Traits::to_char_type(next);
      },
      max_line_bytes_);
}

Expected<void> StdioTransport::Write(std::string_view line) {
  if (Expected<void> valid = CheckOutboundLine(line); !valid) {
    return valid;
  }
  out_->write(line.data(), static_cast<std::streamsize>(line.size()));
  out_->put('\n');
  out_->flush();
  if (!*out_) {
    return MakeError(ErrorCode::kIo, "Could not write a protocol line; the client has gone away");
  }
  return {};
}

}  // namespace dsb::mcp
