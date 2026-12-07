#include <cstdio>
#include <filesystem>
#include <iostream>
#include <istream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <io.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"
#include "dsb/mcp/transport.h"

#include "read_all.h"
#include "support/temp_dir.h"

namespace dsb::mcp {
namespace {

using Lines = std::vector<std::string>;
using testing::ReadAll;

TEST(StdioTransport, FramesLinesFromAStream) {
  std::istringstream in("\r\n{\"a\":1}\r\n\n  \n{\"b\":2}\n{\"c\":3}");
  std::ostringstream out;
  StdioTransport transport(in, out);
  EXPECT_EQ(ReadAll(transport), (Lines{"{\"a\":1}", "{\"b\":2}", "{\"c\":3}"}));
  EXPECT_EQ(transport.Read().status, ReadStatus::kEnd);
}

TEST(StdioTransport, DiscardsOversizedLinesWithoutLosingTheNext) {
  std::istringstream in(std::string(100, 'x') + "\nnext\n" + std::string(4, 'y') + "\n");
  std::ostringstream out;
  StdioTransport transport(in, out, 4);
  EXPECT_EQ(ReadAll(transport), (Lines{"<oversized 4>", "next", "yyyy"}));
}

TEST(StdioTransport, TakesALineAtTheLimitWhicheverItsEnd) {
  std::istringstream in("12345678\r\n12345678\n12345678\r9\n12345678\r");
  std::ostringstream out;
  StdioTransport transport(in, out, 8);
  EXPECT_EQ(ReadAll(transport), (Lines{"12345678", "12345678", "<oversized 8>", "12345678"}));
}

TEST(StdioTransport, HandlesAStreamWithoutBuffer) {
  std::istream in(nullptr);
  std::ostringstream out;
  StdioTransport transport(in, out);
  EXPECT_EQ(transport.Read().status, ReadStatus::kEnd);
}

TEST(StdioTransport, WritesEachLineWithATerminator) {
  std::istringstream in;
  std::ostringstream out;
  StdioTransport transport(in, out);
  ASSERT_TRUE(transport.Write("{\"id\":1}"));
  ASSERT_TRUE(transport.Write("{\"id\":2}"));
  EXPECT_EQ(out.str(), "{\"id\":1}\n{\"id\":2}\n");
}

TEST(StdioTransport, RefusesLineBreaksAndWritesNothing) {
  std::istringstream in;
  std::ostringstream out;
  StdioTransport transport(in, out);
  const Expected<void> written = transport.Write("{\n}");
  ASSERT_FALSE(written);
  EXPECT_EQ(written.error().code, ErrorCode::kInvalidArgument);
  EXPECT_EQ(out.str(), "");
}

TEST(StdioTransport, ReportsAnOutputThatCannotBeWritten) {
  std::istringstream in;
  std::ostringstream out;
  out.setstate(std::ios::badbit);
  StdioTransport transport(in, out);
  const Expected<void> written = transport.Write("{}");
  ASSERT_FALSE(written);
  EXPECT_EQ(written.error().code, ErrorCode::kIo);
}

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
#else
int Duplicate(int fd) {
  return ::dup(fd);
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
#endif

// Points this process's standard output and error at two files while it lives.
class CapturedStdio {
 public:
  explicit CapturedStdio(const std::filesystem::path& dir)
      : out_path_(dir / "stdout.txt"),
        err_path_(dir / "stderr.txt"),
        saved_out_(Save(stdout)),
        saved_err_(Save(stderr)),
        out_(std::fopen(out_path_.string().c_str(), "wb")),
        err_(std::fopen(err_path_.string().c_str(), "wb")) {
    if (out_ != nullptr && err_ != nullptr) {
      static_cast<void>(Redirect(Descriptor(out_), Descriptor(stdout)));
      static_cast<void>(Redirect(Descriptor(err_), Descriptor(stderr)));
    }
  }
  // The descriptor this keeps open on the file that standard output went to.
  [[nodiscard]] int OutDescriptor() const { return out_ != nullptr ? Descriptor(out_) : -1; }
  [[nodiscard]] const std::filesystem::path& OutPath() const { return out_path_; }

  CapturedStdio(const CapturedStdio&) = delete;
  CapturedStdio& operator=(const CapturedStdio&) = delete;
  CapturedStdio(CapturedStdio&&) = delete;
  CapturedStdio& operator=(CapturedStdio&&) = delete;
  ~CapturedStdio() { static_cast<void>(Restore()); }

  // Puts the standard streams back, then returns what went to each.
  [[nodiscard]] std::pair<std::string, std::string> Restore() {
    if (!restored_) {
      restored_ = true;
      Flush();
      static_cast<void>(Redirect(saved_out_, Descriptor(stdout)));
      static_cast<void>(Redirect(saved_err_, Descriptor(stderr)));
      static_cast<void>(CloseDescriptor(saved_out_));
      static_cast<void>(CloseDescriptor(saved_err_));
      for (std::FILE* file : {out_, err_}) {
        if (file != nullptr) {
          static_cast<void>(std::fclose(file));
        }
      }
    }
    return {ReadTextFile(out_path_).value_or(std::string()),
            ReadTextFile(err_path_).value_or(std::string())};
  }

 private:
  // A copy of the stream's descriptor, taken once what it holds has been written.
  static int Save(std::FILE* stream) {
    Flush();
    return Duplicate(Descriptor(stream));
  }

  static void Flush() {
    std::cout.flush();
    std::cerr.flush();
    static_cast<void>(std::fflush(stdout));
    static_cast<void>(std::fflush(stderr));
  }

  std::filesystem::path out_path_;
  std::filesystem::path err_path_;
  int saved_out_;
  int saved_err_;
  std::FILE* out_;
  std::FILE* err_;
  bool restored_ = false;
};

// A story that prints while the server runs would put its text between two protocol messages,
// which ends the client's reading of the stream: it goes to the client's log instead.
TEST(StdioTransport, KeepsStandardOutputForProtocolLines) {
  const dsb::testing::TempDir dir;
  CapturedStdio stdio(dir.Path());
  {
    StdioTransport transport;
    std::printf("printf from a story\n");
    std::cout << "std::cout from a story\n";
    static_cast<void>(transport.Write(R"({"jsonrpc":"2.0","id":1,"result":{}})"));
  }
  std::printf("after the server\n");
  const auto [out, err] = stdio.Restore();
  EXPECT_EQ(out, "{\"jsonrpc\":\"2.0\",\"id\":1,\"result\":{}}\nafter the server\n");
  EXPECT_NE(err.find("printf from a story\n"), std::string::npos) << err;
  EXPECT_NE(err.find("std::cout from a story\n"), std::string::npos) << err;
}

#ifndef _WIN32
// The open descriptors, other than `except`, that lead to the file at `path` and that a child
// process would inherit.
std::vector<int> InheritedDescriptorsOf(const std::filesystem::path& path, int except) {
  constexpr int kHighestChecked = 1024;
  struct stat file{};
  if (::stat(path.c_str(), &file) != 0) {
    ADD_FAILURE() << "cannot stat " << path;
    return {};
  }
  std::vector<int> found;
  for (int fd = 0; fd <= kHighestChecked; ++fd) {
    struct stat descriptor{};
    if (fd == except || ::fstat(fd, &descriptor) != 0) {
      continue;
    }
    const bool same_file = descriptor.st_dev == file.st_dev && descriptor.st_ino == file.st_ino;
    if (same_file && (static_cast<unsigned>(::fcntl(fd, F_GETFD)) & FD_CLOEXEC) == 0U) {
      found.push_back(fd);
    }
  }
  return found;
}

// A program the server starts, such as the workbench window of open_in_gui, must not inherit
// the protocol stream: the client would see no end of it after the server's, until that program
// exits.
TEST(StdioTransport, KeepsTheProtocolStreamFromChildProcesses) {
  const dsb::testing::TempDir dir;
  CapturedStdio stdio(dir.Path());
  const StdioTransport transport;
  EXPECT_EQ(InheritedDescriptorsOf(stdio.OutPath(), stdio.OutDescriptor()), std::vector<int>{});
}
#endif

}  // namespace
}  // namespace dsb::mcp
