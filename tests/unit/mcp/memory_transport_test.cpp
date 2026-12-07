#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/mcp/transport.h"

#include "read_all.h"

namespace dsb::mcp {
namespace {

using Lines = std::vector<std::string>;
using testing::ReadAll;

TEST(MemoryTransport, ReadsQueuedLinesInOrder) {
  MemoryTransport transport;
  transport.PushLine("first");
  transport.PushLine("second");
  EXPECT_EQ(transport.Read().line, "first");
  EXPECT_EQ(transport.Read().line, "second");
  EXPECT_EQ(transport.Read().status, ReadStatus::kEnd);
}

TEST(MemoryTransport, EndsAtOnceWhenNothingIsQueued) {
  MemoryTransport transport;
  EXPECT_EQ(transport.Read().status, ReadStatus::kEnd);
  EXPECT_EQ(transport.Read().status, ReadStatus::kEnd);
}

TEST(MemoryTransport, SkipsBlankAndWhitespaceOnlyLines) {
  MemoryTransport transport;
  transport.PushInput("\n\n  \t\n\r\na\n \r\n\nb\n\n");
  EXPECT_EQ(ReadAll(transport), (Lines{"a", "b"}));
}

TEST(MemoryTransport, StripsOneCarriageReturnBeforeTheTerminator) {
  MemoryTransport transport;
  transport.PushInput("crlf\r\nbare cr\rinside\r\ndouble\r\r\n");
  EXPECT_EQ(ReadAll(transport), (Lines{"crlf", "bare cr\rinside", "double\r"}));
}

TEST(MemoryTransport, ReadsAnUnterminatedTailAsALine) {
  MemoryTransport transport;
  transport.PushInput("one\ntwo");
  EXPECT_EQ(ReadAll(transport), (Lines{"one", "two"}));
}

TEST(MemoryTransport, AcceptsMoreInputAfterTheEnd) {
  MemoryTransport transport;
  transport.PushLine("a");
  EXPECT_EQ(ReadAll(transport), (Lines{"a"}));
  transport.PushLine("b");
  transport.PushInput("c\r\n");
  EXPECT_EQ(ReadAll(transport), (Lines{"b", "c"}));
}

TEST(MemoryTransport, DiscardsOversizedLinesAndReadsOn) {
  MemoryTransport transport(8);
  transport.PushInput("0123456789\nok\n12345678\n123456789");
  EXPECT_EQ(ReadAll(transport), (Lines{"<oversized 8>", "ok", "12345678", "<oversized 8>"}));
}

// The limit is on the message: a "\r" before the line end is no part of it.
TEST(MemoryTransport, TakesALineAtTheLimitWhicheverItsEnd) {
  MemoryTransport transport(8);
  transport.PushInput("12345678\r\n12345678\n12345678\r9\n12345678\r");
  EXPECT_EQ(ReadAll(transport), (Lines{"12345678", "12345678", "<oversized 8>", "12345678"}));
}

TEST(MemoryTransport, PassesBytesThroughUnchanged) {
  MemoryTransport transport;
  const std::string bytes = "\xff\xfe {\"a\":\"\xc3\xa9\"}\t";
  transport.PushLine(bytes);
  EXPECT_EQ(ReadAll(transport), (Lines{bytes}));
}

TEST(MemoryTransport, CollectsWrittenLines) {
  MemoryTransport transport;
  ASSERT_TRUE(transport.Write("{\"a\":1}"));
  ASSERT_TRUE(transport.Write(""));
  EXPECT_EQ(transport.Output(), (Lines{"{\"a\":1}", ""}));
  EXPECT_EQ(transport.TakeOutput(), (Lines{"{\"a\":1}", ""}));
  EXPECT_TRUE(transport.Output().empty());
}

TEST(MemoryTransport, RefusesToWriteLineBreaks) {
  MemoryTransport transport;
  for (const std::string line : {"a\nb", "a\r", "\n"}) {
    const Expected<void> written = transport.Write(line);
    ASSERT_FALSE(written);
    EXPECT_EQ(written.error().code, ErrorCode::kInvalidArgument);
  }
  EXPECT_TRUE(transport.Output().empty());
}

}  // namespace
}  // namespace dsb::mcp
