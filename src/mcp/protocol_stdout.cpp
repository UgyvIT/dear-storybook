#include "protocol_stdout.h"

#include <cstddef>
#include <cstdio>
#include <iostream>
#include <memory>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace dsb::mcp {
namespace {

#ifdef _WIN32
int Duplicate(int fd) {
  return _dup(fd);
}
int Redirect(int from, int to) {
  return _dup2(from, to);
}
int CloseDescriptor(int fd) {
  return _close(fd);
}
int Descriptor(std::FILE* file) {
  return _fileno(file);
}
std::FILE* OpenForWriting(int fd) {
  _setmode(fd, _O_BINARY);  // the protocol wants its line terminators unchanged
  return _fdopen(fd, "wb");
}
#else
// Close-on-exec: the copy is the protocol's alone. A program the server starts (the workbench
// window of open_in_gui, a build) would otherwise hold it open, and the client would see the
// stream end only when that program does. Windows children inherit only the handles they are
// given.
int Duplicate(int fd) {
  return ::fcntl(fd, F_DUPFD_CLOEXEC, 0);
}
int Redirect(int from, int to) {
  return ::dup2(from, to);
}
int CloseDescriptor(int fd) {
  return ::close(fd);
}
int Descriptor(std::FILE* file) {
  return ::fileno(file);
}
std::FILE* OpenForWriting(int fd) {
  return ::fdopen(fd, "wb");
}
#endif

void FlushStandardOutput() {
  std::cout.flush();
  static_cast<void>(std::fflush(stdout));
}

}  // namespace

std::unique_ptr<ProtocolStdout> ProtocolStdout::TakeOver() {
  FlushStandardOutput();
  const int out = Descriptor(stdout);
  const int saved = out < 0 ? -1 : Duplicate(out);
  if (saved < 0) {
    return nullptr;
  }
  std::FILE* file = OpenForWriting(saved);
  if (file == nullptr) {
    static_cast<void>(CloseDescriptor(saved));
    return nullptr;
  }
  if (Redirect(Descriptor(stderr), out) < 0) {
    static_cast<void>(std::fclose(file));
    return nullptr;
  }
  return std::unique_ptr<ProtocolStdout>(new ProtocolStdout(file));
}

ProtocolStdout::ProtocolStdout(std::FILE* file) : file_(file), buffer_(file), stream_(&buffer_) {}

ProtocolStdout::~ProtocolStdout() {
  stream_.flush();
  FlushStandardOutput();
  static_cast<void>(Redirect(Descriptor(file_), Descriptor(stdout)));
  static_cast<void>(std::fclose(file_));
}

ProtocolStdout::FileBuffer::int_type ProtocolStdout::FileBuffer::overflow(int_type c) {
  if (traits_type::eq_int_type(c, traits_type::eof())) {
    return traits_type::not_eof(c);
  }
  return std::fputc(c, file_) == EOF ? traits_type::eof() : c;
}

std::streamsize ProtocolStdout::FileBuffer::xsputn(const char* data, std::streamsize count) {
  return static_cast<std::streamsize>(std::fwrite(data, 1, static_cast<std::size_t>(count), file_));
}

int ProtocolStdout::FileBuffer::sync() {
  return std::fflush(file_) == 0 ? 0 : -1;
}

}  // namespace dsb::mcp
