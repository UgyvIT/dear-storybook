// What the supervisor does with requests it refuses, and with a client that takes no replies.

#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/mcp/json_rpc.h"
#include "dsb/mcp/supervisor.h"

#include "supervisor_test_client.h"

namespace dsb::mcp {
namespace {

using namespace std::chrono_literals;
using testing::Contains;
using testing::ErrorMessage;
using testing::Info;
using testing::Options;
using testing::RestartTool;
using testing::RunningSupervisor;

// A refused request does nothing else: a tool of the supervisor's own with an id the worker is
// still serving used to run, and its reply and the one to the worker's request both carried
// that id. The restart answered the hung request first.
TEST(SupervisorRefusal, RefusesItsOwnToolUnderAnIdStillInUse) {
  Supervisor supervisor(Info(), Options(200ms));
  ASSERT_TRUE(supervisor.AddTool(RestartTool(supervisor)));
  RunningSupervisor running(supervisor);
  running.Client().Send(
      R"({"jsonrpc":"2.0","id":7,"method":"tools/call","params":{"name":"hang"}})");
  const Json refused = running.Call(7, "restart");
  ASSERT_TRUE(refused.is_object()) << "no reply to the restart";
  EXPECT_EQ(refused.value("error", Json::object()).value("code", 0), kInvalidRequest)
      << refused.dump();
  EXPECT_TRUE(Contains(ErrorMessage(refused), "tools/call hang"));
}

// An initialize refused for its id was not sent: the handshake a new worker is given stays the
// one the client made, notification included. It used to be replaced by the refused request.
TEST(SupervisorRefusal, KeepsTheHandshakeWhenItRefusesAnInitialize) {
  Supervisor supervisor(Info(), Options(200ms));
  ASSERT_TRUE(supervisor.AddTool(RestartTool(supervisor)));
  RunningSupervisor running(supervisor);
  const Json handshake = {{"protocolVersion", "2025-06-18"},
                          {"capabilities", Json::object()},
                          {"clientInfo", {{"name", "test"}, {"version", "1"}}}};
  ASSERT_TRUE(running.Request(1, "initialize", handshake).contains("result"));
  running.Client().Send(R"({"jsonrpc":"2.0","method":"notifications/initialized"})");
  running.Client().Send(
      R"({"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"hang"}})");
  const Json refused = running.Request(2, "initialize", handshake);
  ASSERT_EQ(refused.value("error", Json::object()).value("code", 0), kInvalidRequest)
      << refused.dump();
  ASSERT_EQ(running.Call(3, "restart")["result"]["structuredContent"]["restarted"], true);
  const Json after = running.Call(4, "render");
  EXPECT_EQ(after["result"]["initializes"], 1) << after.dump();
  EXPECT_EQ(after["result"]["notified"], 1) << "the replay left the notification out";
}

// A client that takes no replies: every write fails. It hands out requests one by one, each
// after the first only once a reply to it has failed, and counts what it was asked for.
class DeafClient final : public Transport {
 public:
  [[nodiscard]] ReadResult Read() override {
    std::unique_lock lock(mutex_);
    ++reads_;
    if (reads_ > 1) {
      changed_.wait_for(lock, 20s, [this] { return failed_writes_ > 0; });
    }
    if (reads_ > kRequests) {
      return ReadResult{};
    }
    const Json request = {{"jsonrpc", "2.0"},
                          {"id", reads_},
                          {"method", "tools/call"},
                          {"params", {{"name", "render"}, {"arguments", Json::object()}}}};
    return {.status = ReadStatus::kLine, .line = request.dump()};
  }

  [[nodiscard]] Expected<void> Write(std::string_view /*line*/) override {
    {
      const std::scoped_lock lock(mutex_);
      ++failed_writes_;
    }
    changed_.notify_all();
    return MakeError(ErrorCode::kIo, "the client is gone");
  }

  [[nodiscard]] int Reads() {
    const std::scoped_lock lock(mutex_);
    return reads_;
  }

 private:
  static constexpr int kRequests = 3;

  std::mutex mutex_;
  std::condition_variable changed_;
  int reads_ = 0;
  int failed_writes_ = 0;
};

// As the server does: no reply can reach the client any more, so serving it is over. The
// supervisor used to read and forward the rest of its input, to a worker restarted as needed.
TEST(SupervisorRefusal, StopsServingAClientThatTakesNoReplies) {
  Supervisor supervisor(Info(), Options());
  DeafClient client;
  const Expected<void> served = supervisor.Run(client);
  ASSERT_FALSE(served);
  EXPECT_EQ(served.error().message, "the client is gone");
  EXPECT_LE(client.Reads(), 2) << "it read on after a reply could not be written";
}

}  // namespace
}  // namespace dsb::mcp
