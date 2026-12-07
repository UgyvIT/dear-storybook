// The supervisor against a stand-in worker (fake_worker.cpp) that can crash, dawdle or hang.

#include "dsb/mcp/supervisor.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/mcp/json_rpc.h"

#include "supervisor_test_client.h"
#include "support/temp_dir.h"

namespace dsb::mcp {
namespace {

using namespace std::chrono_literals;
using testing::LogCapture;
using testing::RunningSupervisor;

SupervisorOptions Options(std::chrono::milliseconds stop_timeout = 20s) {
  return {.worker = {.program = DSB_MCP_FAKE_WORKER}, .stop_timeout = stop_timeout};
}

ServerInfo Info() {
  return {.name = "supervisor-test", .version = "1"};
}

int Pid(const Json& reply) {
  EXPECT_TRUE(reply.contains("result")) << reply.dump();
  return reply.value("result", Json::object()).value("pid", 0);
}

std::string ErrorMessage(const Json& reply) {
  EXPECT_TRUE(reply.contains("error")) << reply.dump();
  return reply.value("error", Json::object()).value("message", "");
}

// A tool run by the supervisor that replaces the worker, as reload does after a build.
Tool RestartTool(Supervisor& supervisor) {
  return {.name = "restart", .handler = [&supervisor](const Json& /*arguments*/) {
            if (Expected<void> restarted = supervisor.RestartWorker(); !restarted) {
              throw ToolError(restarted.error());
            }
            return ToolResult::Success({{"restarted", true}});
          }};
}

bool Logged(const LogCapture& log, LogLevel level, std::string_view category,
            std::string_view text) {
  return std::ranges::any_of(log.Records(), [&](const LogCapture::Record& record) {
    return record.level == level && record.category == category
           && record.message.find(text) != std::string::npos;
  });
}

bool Contains(const std::string& text, std::string_view part) {
  return text.find(part) != std::string::npos;
}

// The worker's last words reached the client...
void ExpectCrashReply(const Json& crash) {
  EXPECT_EQ(crash.at("error").at("code"), kWorkerUnavailable);
  EXPECT_TRUE(Contains(ErrorMessage(crash), "crashed while serving tools/call crash"));
  EXPECT_EQ(crash.at("error").at("data").at("exitCode"), 70);
  EXPECT_TRUE(Contains(crash.at("error").at("data").value("stderr", ""), "boom: something broke"));
}

// ...and the log, with the worker's own lines.
void ExpectCrashLogged(const LogCapture& log) {
  EXPECT_TRUE(Logged(log, LogLevel::kWarn, "fake", "about to crash"));
  EXPECT_TRUE(Logged(log, LogLevel::kWarn, "worker", "boom: something broke"));
  EXPECT_TRUE(Logged(log, LogLevel::kError, "mcp", "exited unasked with exit code 70"));
}

bool MentionsTheReplay(const std::vector<std::string>& lines) {
  return std::ranges::any_of(
      lines, [](const std::string& line) { return Contains(line, "dearstorybook-supervisor"); });
}

TEST(Supervisor, ForwardsRequestsAndRepliesBothWays) {
  Supervisor supervisor(Info(), Options());
  RunningSupervisor running(supervisor);
  const Json reply = running.Call(1, "render");
  EXPECT_EQ(reply.at("result").at("tool"), "render");
  const int worker = Pid(reply);
  EXPECT_GT(worker, 0);
  EXPECT_EQ(Pid(running.Request(2, "ping")), worker);  // one worker serves on
  running.Stop();
  EXPECT_TRUE(running.Served());
}

TEST(Supervisor, RunsItsOwnToolsAndForwardsTheRest) {
  Supervisor supervisor(Info(), Options());
  ASSERT_TRUE(supervisor.AddTool({.name = "here", .handler = [](const Json& /*arguments*/) {
                                    return ToolResult::Success({{"here", true}});
                                  }}));
  RunningSupervisor running(supervisor);
  const Json here = running.Call(1, "here");
  EXPECT_EQ(here.at("result").at("structuredContent"), Json({{"here", true}})) << here.dump();
  EXPECT_EQ(running.Call(2, "elsewhere")["result"]["tool"], "elsewhere");
}

TEST(Supervisor, AnswersLinesThatAreNoMessagesItself) {
  Supervisor supervisor(Info(), Options());
  RunningSupervisor running(supervisor);
  running.Client().Send("not json");
  EXPECT_EQ(running.Client().ReplyTo(nullptr)["error"]["code"], kParseError);
}

// Such a line cannot go out as one line; its refusal used to end every later write to the client.
TEST(Supervisor, DropsAWorkerLineWithACarriageReturnInsideAndServesOn) {
  Supervisor supervisor(Info(), Options());
  RunningSupervisor running(supervisor);
  EXPECT_EQ(running.Call(1, "stray")["result"]["tool"], "stray");
  EXPECT_EQ(running.Call(2, "render")["result"]["tool"], "render");
  running.Stop();
  EXPECT_TRUE(running.Served());
}

TEST(Supervisor, AnswersTheRequestsOfACrashedWorkerAndStartsANewOne) {
  const LogCapture log;
  Supervisor supervisor(Info(), Options());
  RunningSupervisor running(supervisor);
  const int first = Pid(running.Request(1, "initialize",
                                        {{"protocolVersion", "2025-06-18"},
                                         {"capabilities", Json::object()},
                                         {"clientInfo", {{"name", "test"}, {"version", "1"}}}}));
  running.Client().Send(R"({"jsonrpc":"2.0","method":"notifications/initialized"})");

  const Json crash = running.Call(2, "crash");
  const Json after = running.Call(3, "render");
  EXPECT_NE(Pid(after), first);
  EXPECT_EQ(after.at("result").at("initialized"), true);  // the new worker was initialized again
  running.Stop();
  ExpectCrashReply(crash);
  ExpectCrashLogged(log);
  EXPECT_FALSE(MentionsTheReplay(running.Client().Written()));  // its reply was dropped
}

// A worker started for the client's own initialize gets that one only, not a replay of it too.
TEST(Supervisor, InitializesAWorkerStartedForTheHandshakeOnce) {
  Supervisor supervisor(Info(), Options());
  RunningSupervisor running(supervisor);
  static_cast<void>(running.Call(1, "crash"));  // gone before the handshake
  const Json reply = running.Request(2, "initialize",
                                     {{"protocolVersion", "2025-06-18"},
                                      {"capabilities", Json::object()},
                                      {"clientInfo", {{"name", "test"}, {"version", "1"}}}});
  EXPECT_EQ(reply.at("result").at("initializes"), 1) << reply.dump();
  running.Client().Send(R"({"jsonrpc":"2.0","method":"notifications/initialized"})");
  static_cast<void>(running.Call(3, "crash"));
  EXPECT_EQ(running.Call(4, "render")["result"]["initializes"], 1) << "replayed once";
}

// Two replies to one id cannot be told apart, and the reply to the second request used to be
// dropped, leaving the client waiting for it. The first request hangs until the restart, so
// that its id is in use however slowly this runs, and the refusal is the only reply to it.
TEST(Supervisor, RefusesARequestWhoseIdIsStillInUse) {
  Supervisor supervisor(Info(), Options(200ms));
  ASSERT_TRUE(supervisor.AddTool(RestartTool(supervisor)));
  RunningSupervisor running(supervisor);
  running.Client().Send(
      R"({"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"hang"}})");
  const Json refused = running.Call(2, "render");
  ASSERT_TRUE(refused.is_object()) << "no reply to the second request with id 2";
  EXPECT_EQ(refused.value("error", Json::object()).value("code", 0), kInvalidRequest)
      << refused.dump();
  EXPECT_TRUE(Contains(ErrorMessage(refused), "tools/call hang"));
  EXPECT_EQ(running.Call(3, "restart")["result"]["structuredContent"]["restarted"], true);
  EXPECT_EQ(running.Call(4, "render")["result"]["tool"], "render");
  running.Stop();
  // The hung request kept its id: the restart's answer to it names it, once.
  EXPECT_EQ(std::ranges::count_if(running.Client().Written(),
                                  [](const std::string& line) {
                                    return Contains(line, R"("id":2)")
                                           && Contains(line, "before it answered tools/call hang");
                                  }),
            1);
}

TEST(Supervisor, RestartsTheWorkerAfterItAnsweredWhatItWasSent) {
  Supervisor supervisor(Info(), Options());
  ASSERT_TRUE(supervisor.AddTool(RestartTool(supervisor)));
  RunningSupervisor running(supervisor);
  const int first = Pid(running.Call(1, "render"));
  running.Client().Send(
      R"({"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"slow"}})");
  EXPECT_EQ(running.Call(3, "restart")["result"]["structuredContent"]["restarted"], true);
  EXPECT_EQ(Pid(running.Client().ReplyTo(2)), first);  // the old worker finished first
  EXPECT_NE(Pid(running.Call(4, "render")), first);
}

TEST(Supervisor, KillsAWorkerThatDoesNotFinishInTime) {
  Supervisor supervisor(Info(), Options(200ms));
  ASSERT_TRUE(supervisor.AddTool(RestartTool(supervisor)));
  RunningSupervisor running(supervisor);
  const int first = Pid(running.Call(1, "render"));
  running.Client().Send(
      R"({"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"hang"}})");
  EXPECT_EQ(running.Call(3, "restart")["result"]["structuredContent"]["restarted"], true);
  const Json hung = running.Client().ReplyTo(2);
  EXPECT_EQ(hung.at("error").at("code"), kWorkerUnavailable);
  EXPECT_NE(ErrorMessage(hung).find("stopped before it answered tools/call hang"),
            std::string::npos);
  EXPECT_NE(Pid(running.Call(4, "render")), first);
}

// A request larger than the pipe to a worker that reads no more used to block the supervisor
// until the worker read it: never, so the restart that would end the hang was never read.
TEST(Supervisor, RestartsAHungWorkerItStillHasLinesFor) {
  Supervisor supervisor(Info(), Options(200ms));
  ASSERT_TRUE(supervisor.AddTool(RestartTool(supervisor)));
  RunningSupervisor running(supervisor);
  const int first = Pid(running.Call(1, "render"));
  running.Client().Send(
      R"({"jsonrpc":"2.0","id":2,"method":"tools/call","params":{"name":"hang"}})");
  const Json large{{"text", std::string(std::size_t{4} << 20U, 'x')}};
  running.Client().Send(Json{{"jsonrpc", "2.0"},
                             {"id", 3},
                             {"method", "tools/call"},
                             {"params", {{"name", "render"}, {"arguments", large}}}}
                            .dump());
  EXPECT_EQ(running.Call(4, "restart")["result"]["structuredContent"]["restarted"], true);
  EXPECT_EQ(running.Client().ReplyTo(2)["error"]["code"], kWorkerUnavailable);
  EXPECT_EQ(running.Client().ReplyTo(3)["error"]["code"], kWorkerUnavailable);
  EXPECT_NE(Pid(running.Call(5, "render")), first);
}

TEST(Supervisor, ReportsAWorkerThatCannotStart) {
  const dsb::testing::TempDir temp;
  SupervisorOptions options = Options();
  options.worker.program = (temp.Path() / "no-such-worker").string();
  Supervisor supervisor(Info(), options);
  RunningSupervisor running(supervisor);
  const Json reply = running.Call(1, "render");
  EXPECT_EQ(reply.at("error").at("code"), kWorkerUnavailable);
  EXPECT_NE(ErrorMessage(reply).find("could not be started"), std::string::npos);
  running.Stop();
  EXPECT_TRUE(running.Served());
}

TEST(Supervisor, LetsTheWorkerFinishWhenTheClientLeaves) {
  Supervisor supervisor(Info(), Options());
  RunningSupervisor running(supervisor);
  running.Client().Send(
      R"({"jsonrpc":"2.0","id":1,"method":"tools/call","params":{"name":"slow"}})");
  running.Stop();
  EXPECT_EQ(running.Client().ReplyTo(1)["result"]["tool"], "slow");
}

}  // namespace
}  // namespace dsb::mcp
