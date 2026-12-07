// The supervisor's writer to its client: it stops at the first write that fails.

#include "client_writer.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/mcp/transport.h"

namespace dsb::mcp {
namespace {

// Takes `room` lines, then fails every write.
class ClosingClient final : public Transport {
 public:
  explicit ClosingClient(std::size_t room) : room_(room) {}

  [[nodiscard]] ReadResult Read() override { return {}; }
  [[nodiscard]] Expected<void> Write(std::string_view line) override {
    ++writes_;
    if (lines_.size() >= room_) {
      return MakeError(ErrorCode::kIo, "the client is gone");
    }
    lines_.emplace_back(line);
    return {};
  }

  [[nodiscard]] const std::vector<std::string>& Lines() const { return lines_; }
  [[nodiscard]] int Writes() const { return writes_; }

 private:
  std::size_t room_;
  std::vector<std::string> lines_;
  int writes_ = 0;
};

TEST(ClientWriter, WritesNothingWithoutAClient) {
  ClientWriter writer;
  writer.Write("lost");
  EXPECT_FALSE(writer.Failed());
  EXPECT_FALSE(writer.Detach().has_value());
}

TEST(ClientWriter, StopsAtTheFirstWriteThatFailsAndKeepsIt) {
  ClosingClient client(1);
  ClientWriter writer;
  writer.Attach(client);
  writer.Write("one");
  EXPECT_FALSE(writer.Failed());
  writer.Write("two");
  EXPECT_TRUE(writer.Failed());
  writer.Write("three");
  EXPECT_EQ(client.Lines(), std::vector<std::string>{"one"});
  EXPECT_EQ(client.Writes(), 2) << "it wrote on after a write failed";
  const std::optional<Error> failure = writer.Detach();
  ASSERT_TRUE(failure.has_value());
  EXPECT_EQ(failure.value_or(Error{}).message, "the client is gone");
}

}  // namespace
}  // namespace dsb::mcp
