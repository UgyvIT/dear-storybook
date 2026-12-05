#include <istream>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/mcp/transport.h"

#include "read_all.h"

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

}  // namespace
}  // namespace dsb::mcp
