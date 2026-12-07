#pragma once

// Transports move newline-delimited protocol lines between a server and its client. Every
// transport frames input the same way: lines end at '\n', a trailing '\r' is dropped, blank
// lines are skipped, the last line counts even without a terminator, and a line longer than
// the limit is discarded (reported as kOversized) instead of being buffered without bound.

#include <cstddef>
#include <iosfwd>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/expected.h"

namespace dsb::mcp {

/// Default limit for one incoming line. Requests are small; the limit only protects memory.
inline constexpr std::size_t kDefaultMaxLineBytes = std::size_t{8} * 1024 * 1024;

/// What Transport::Read produced.
enum class ReadStatus {
  kLine,       ///< `line` holds one message line.
  kOversized,  ///< A line exceeded the limit and was discarded up to its terminator.
  kEnd,        ///< The input is exhausted.
};

/// The outcome of one Transport::Read.
struct ReadResult {
  ReadStatus status = ReadStatus::kEnd;
  /// kLine: the line without its terminator; never blank.
  std::string line{};
  /// kOversized: the limit, in bytes, that the discarded line exceeded.
  std::size_t limit = 0;
};

/// A bidirectional channel of protocol lines. Read is called from one thread; Write may be
/// called from another, one call at a time, as the Supervisor does.
class Transport {
 public:
  Transport() = default;
  Transport(const Transport&) = delete;
  Transport& operator=(const Transport&) = delete;
  Transport(Transport&&) = delete;
  Transport& operator=(Transport&&) = delete;
  virtual ~Transport() = default;

  /// Blocks until the next line is available or the input ends.
  [[nodiscard]] virtual ReadResult Read() = 0;

  /// Sends one line: the terminator is appended and the line is flushed at once. Fails with
  /// kInvalidArgument if `line` contains a line break (it would split the message) and with
  /// kIo if the peer can no longer be written to.
  [[nodiscard]] virtual Expected<void> Write(std::string_view line) = 0;
};

class ProtocolStdout;

/// Lines over standard streams: by default the process's stdin and stdout, which then carry
/// protocol lines only (logs go to stderr). Other streams can be passed for tests and pipes.
class StdioTransport final : public Transport {
 public:
  /// Reads std::cin and writes the process's standard output, both in binary mode where the
  /// platform distinguishes it, so that line terminators pass unchanged. While the transport
  /// lives, standard output is its own: whatever else the process prints there (printf or
  /// std::cout in a story) goes to standard error instead.
  StdioTransport();

  /// Reads `in` and writes `out`; both must outlive the transport.
  StdioTransport(std::istream& in, std::ostream& out,
                 std::size_t max_line_bytes = kDefaultMaxLineBytes);

  StdioTransport(const StdioTransport&) = delete;
  StdioTransport& operator=(const StdioTransport&) = delete;
  StdioTransport(StdioTransport&&) = delete;
  StdioTransport& operator=(StdioTransport&&) = delete;
  ~StdioTransport() override;

  [[nodiscard]] ReadResult Read() override;
  [[nodiscard]] Expected<void> Write(std::string_view line) override;

 private:
  std::istream* in_;   // never null
  std::ostream* out_;  // never null
  std::size_t max_line_bytes_;
  std::unique_ptr<ProtocolStdout> stdout_;  // set by the default constructor
};

/// Lines in memory, for in-process servers and tests: input is queued up front (or between
/// reads) and written lines are collected. Read reports kEnd whenever the queue is drained.
class MemoryTransport final : public Transport {
 public:
  explicit MemoryTransport(std::size_t max_line_bytes = kDefaultMaxLineBytes);

  /// Queues raw input bytes, framed exactly as stdin would be. The end of the queued bytes
  /// counts as the end of the input, so an unterminated tail is read as a complete line.
  void PushInput(std::string_view bytes);

  /// Queues one line; a terminator is appended.
  void PushLine(std::string_view line);

  [[nodiscard]] ReadResult Read() override;
  [[nodiscard]] Expected<void> Write(std::string_view line) override;

  /// Every line written so far, in order, without terminators.
  [[nodiscard]] const std::vector<std::string>& Output() const noexcept { return output_; }

  /// Returns the written lines and forgets them.
  [[nodiscard]] std::vector<std::string> TakeOutput();

 private:
  std::size_t max_line_bytes_;
  std::string input_;
  std::size_t position_ = 0;
  std::vector<std::string> output_;
};

}  // namespace dsb::mcp
