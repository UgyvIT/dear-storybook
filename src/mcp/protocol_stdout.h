#pragma once

#include <cstdio>
#include <memory>
#include <ostream>
#include <streambuf>

namespace dsb::mcp {

/// The process's standard output, kept for protocol lines. Anything else printed there, such
/// as a story's printf or std::cout, would land between two messages and break the client's
/// reading of the stream; while this lives, file descriptor 1 (and with it stdout and
/// std::cout) is standard error, the client's log, and the protocol writes to a private copy
/// of what it was. The destructor puts standard output back.
class ProtocolStdout {
 public:
  /// Null when standard output cannot be set aside; the protocol then shares it.
  [[nodiscard]] static std::unique_ptr<ProtocolStdout> TakeOver();

  ProtocolStdout(const ProtocolStdout&) = delete;
  ProtocolStdout& operator=(const ProtocolStdout&) = delete;
  ProtocolStdout(ProtocolStdout&&) = delete;
  ProtocolStdout& operator=(ProtocolStdout&&) = delete;
  ~ProtocolStdout();

  /// Where protocol lines go: what standard output was.
  [[nodiscard]] std::ostream& Stream() noexcept { return stream_; }

 private:
  // A stream buffer over a C stream, which does the buffering.
  class FileBuffer final : public std::streambuf {
   public:
    explicit FileBuffer(std::FILE* file) noexcept : file_(file) {}

   protected:
    int_type overflow(int_type c) override;
    std::streamsize xsputn(const char* data, std::streamsize count) override;
    int sync() override;

   private:
    std::FILE* file_;
  };

  explicit ProtocolStdout(std::FILE* file);

  std::FILE* file_;  // owned: closed by the destructor
  FileBuffer buffer_;
  std::ostream stream_;
};

}  // namespace dsb::mcp
