// Child processes against a test program built beside these tests: output and exit codes,
// arguments passed verbatim, input, full pipes, timeouts, line protocols over pipes, kills and
// detached starts.

#include "dsb/base/process.h"

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <format>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "support/expected_access.h"
#include "support/temp_dir.h"

namespace dsb {
namespace {

using namespace std::chrono_literals;
using Status = LineRead::Status;

ProcessSpec Child(std::vector<std::string> args) {
  return ProcessSpec{.program = DSB_PROCESS_TEST_CHILD, .args = std::move(args)};
}

ProcessResult RunChild(std::vector<std::string> args, std::string_view input = {},
                       std::chrono::milliseconds timeout = 60s) {
  Expected<ProcessResult> result = RunProcess(Child(std::move(args)), input, timeout);
  EXPECT_TRUE(result) << result.error().ToString();
  return result.value_or(ProcessResult{.exit_code = -1});
}

ChildProcess Spawn(std::vector<std::string> args) {
  return testing::ValueOf(ChildProcess::Spawn(Child(std::move(args))));
}

TEST(RunProcess, ReturnsTheExitCodeAndBothOutputs) {
  EXPECT_EQ(RunChild({"exit", "7"}).exit_code, 7);
  const ProcessResult printed = RunChild({"stderr", "trouble"});
  EXPECT_EQ(printed.exit_code, 0);
  EXPECT_EQ(printed.out, "");
  EXPECT_EQ(printed.err, "trouble");
  EXPECT_FALSE(printed.timed_out);
}

TEST(RunProcess, PassesArgumentsVerbatim) {
  std::vector<std::string> args{"args",          "two words", "",        "\"quoted\"",
                                R"(back\slash)", R"(tail\)",  R"(a\"b)", "*.cpp"};
#ifndef _WIN32
  args.emplace_back("\xC3\xA1rv\xC3\xADzt\xC5\xB1r\xC5\x91");  // UTF-8; Windows' argv is ANSI
#endif
  std::string expected;
  for (std::size_t i = 1; i < args.size(); ++i) {
    expected += args[i] + "\n";
  }
  EXPECT_EQ(RunChild(args).out, expected);
}

TEST(RunProcess, FeedsTheInputAndClosesIt) {
  EXPECT_EQ(RunChild({"echo"}, "first\nsecond\n").out, "first\nsecond\n");
  EXPECT_EQ(RunChild({"echo"}).out, "");
}

// The child exits while a write of its input waits for room in the pipe: the write returns what
// it wrote, and the SIGPIPE the system raised with it used to end this process.
TEST(RunProcess, OutlivesAChildThatExitsWithItsInputHalfWritten) {
  const std::string input(std::size_t{4} << 20U, 'x');
  EXPECT_EQ(RunChild({"sleep", "200"}, input).exit_code, 0);
}

TEST(RunProcess, DrainsBothPipesSoAChattyChildNeverBlocks) {
  constexpr std::size_t kBytes = std::size_t{4} * 1024 * 1024;
  const ProcessResult result = RunChild({"flood", std::to_string(kBytes)});
  EXPECT_EQ(result.exit_code, 0);
  EXPECT_EQ(result.out.size(), kBytes);
  EXPECT_EQ(result.err.size(), kBytes);
}

TEST(RunProcess, KillsAChildThatOutlivesItsTimeout) {
  const auto start = std::chrono::steady_clock::now();
  const ProcessResult result = RunChild({"sleep", "60000"}, {}, 200ms);
  EXPECT_TRUE(result.timed_out);
  EXPECT_NE(result.exit_code, 0);
  EXPECT_LT(std::chrono::steady_clock::now() - start, 20s);
}

TEST(RunProcess, ReportsAMissingProgram) {
  const Expected<ProcessResult> result = RunProcess(
      {.program = (std::filesystem::path(DSB_PROCESS_TEST_CHILD).parent_path() / "no-such-program")
                      .string()});
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kNotFound);
  EXPECT_NE(result.error().message.find("no-such-program"), std::string::npos);
}

#ifndef _WIN32
TEST(RunProcess, LooksUpABareProgramNameOnPath) {
  const Expected<ProcessResult> result =
      RunProcess({.program = "sh", .args = {"-c", "echo found; exit 3"}});
  ASSERT_TRUE(result) << result.error().ToString();
  EXPECT_EQ(result->out, "found\n");
  EXPECT_EQ(result->exit_code, 3);
}

TEST(RunProcess, ReportsADeathBySignalAsANegativeCode) {
  EXPECT_EQ(RunChild({"terminate"}).exit_code, -15);  // SIGTERM
}

// What a child starts runs under it, as a build's compilers run under the build tool: a timeout
// that ended the child alone left them running, to race the next build.
TEST(RunProcess, EndsWhatTheChildStartedWhenItTimesOut) {
  const testing::TempDir temp;
  const Expected<ProcessResult> result =
      RunProcess({.program = "sh",
                  .args = {"-c", "(sleep 0.5; touch survived) & wait"},
                  .working_dir = temp.Path()},
                 {}, 100ms);
  ASSERT_TRUE(result) << result.error().ToString();
  EXPECT_TRUE(result->timed_out);
  std::this_thread::sleep_for(800ms);
  EXPECT_FALSE(std::filesystem::exists(temp.Path() / "survived"));
}
#endif

// Sends `text` to an echoing child and returns the line that came back, or "<status N>".
std::string EchoBack(ChildProcess& child, std::string_view text) {
  if (!child.WriteLine(text)) {
    return "<write failed>";
  }
  const LineRead read = child.ReadLine(10s);
  return read.status == Status::kLine ? read.line
                                      : std::format("<status {}>", static_cast<int>(read.status));
}

TEST(RunProcess, RunsInTheGivenWorkingDirectory) {
  const testing::TempDir temp;
  ProcessSpec spec = Child({"touch", "here.txt"});
  spec.working_dir = temp.Path();
  const Expected<ProcessResult> result = RunProcess(spec);
  ASSERT_TRUE(result) << result.error().ToString();
  EXPECT_TRUE(std::filesystem::exists(temp.Path() / "here.txt"));
}

TEST(RunProcess, ResolvesARelativeProgramPathAgainstItsOwnDirectoryNotTheChilds) {
  const testing::TempDir temp;
  const std::filesystem::path child = std::filesystem::relative(DSB_PROCESS_TEST_CHILD);
  if (child.empty()) {
    GTEST_SKIP() << "no relative path leads to the test child, on another drive, say";
  }
  const std::filesystem::path relative = std::filesystem::path(".") / child;
  const Expected<ProcessResult> result =
      RunProcess({.program = relative.string(), .args = {"exit", "5"}, .working_dir = temp.Path()});
  ASSERT_TRUE(result) << result.error().ToString();
  EXPECT_EQ(result->exit_code, 5);
}

TEST(RunProcess, ReportsAMissingWorkingDirectory) {
  const testing::TempDir temp;
  ProcessSpec spec = Child({"exit", "0"});
  spec.working_dir = temp.Path() / "missing";
  const Expected<ProcessResult> result = RunProcess(spec);
  ASSERT_FALSE(result);
  EXPECT_EQ(result.error().code, ErrorCode::kNotFound);
  EXPECT_NE(result.error().message.find("missing"), std::string::npos);
}

TEST(ChildProcess, AnswersLineByLine) {
  ChildProcess child = Spawn({"echo"});
  EXPECT_GT(child.Id(), 0);
  EXPECT_EQ(EchoBack(child, "hello"), "hello");
  EXPECT_EQ(EchoBack(child, ""), "");
  EXPECT_EQ(EchoBack(child, R"({"jsonrpc":"2.0"})"), R"({"jsonrpc":"2.0"})");
  child.CloseInput();
  EXPECT_EQ(child.ReadLine(10s).status, Status::kClosed);
  EXPECT_EQ(child.Wait(10s), 0);
  EXPECT_FALSE(child.IsAlive());
}

// A line many reads long, as a tool result with images is: it arrives whole, with the lines
// around it.
TEST(ChildProcess, ReadsALineManyReadsLong) {
  ChildProcess child = Spawn({"echo"});
  std::string long_line(std::size_t{16} * 1024 * 1024, 'x');
  long_line.back() = 'y';
  EXPECT_EQ(EchoBack(child, "before"), "before");
  const std::string echoed = EchoBack(child, long_line);
  // Not EXPECT_EQ, whose failure would print both lines, 32 MiB in all.
  EXPECT_TRUE(echoed == long_line)
      << "echoed " << echoed.size() << " bytes, starting " << echoed.substr(0, 40);
  EXPECT_EQ(EchoBack(child, "after"), "after");
}

TEST(ChildProcess, TimesOutWhileNoLineIsComplete) {
  ChildProcess child = Spawn({"echo"});
  EXPECT_EQ(child.ReadLine(50ms).status, Status::kTimeout);
  EXPECT_TRUE(child.IsAlive());
}

TEST(ChildProcess, SplitsCarriageReturnLinesAndKeepsAnUnfinishedLastLine) {
  ChildProcess child = Spawn({"lines"});
  std::vector<std::string> lines;
  for (LineRead read = child.ReadLine(10s); read.status == Status::kLine;
       read = child.ReadLine(10s)) {
    lines.push_back(read.line);
  }
  EXPECT_EQ(lines, (std::vector<std::string>{"one", "two", "three"}));
}

TEST(ChildProcess, KeepsTheTailOfStderr) {
  constexpr std::size_t kBytes = 3U * ChildProcess::kErrorTailBytes;
  ChildProcess child = Spawn({"flood", std::to_string(kBytes)});
  LineRead read = child.ReadLine(10s);
  while (read.status == Status::kLine) {
    read = child.ReadLine(10s);
  }
  ASSERT_EQ(read.status, Status::kClosed);  // not a timeout, which the loop would wait out forever
  ASSERT_EQ(child.Wait(10s), 0);
  EXPECT_EQ(child.ErrorTail(), std::string(ChildProcess::kErrorTailBytes, 'x'));
}

TEST(ChildProcess, PassesStderrOnLineByLine) {
  std::mutex mutex;
  std::vector<std::string> lines;
  Expected<ChildProcess> child = ChildProcess::Spawn(
      Child({"stderr", "first\r\nsecond\nunfinished"}), [&](std::string_view line) {
        const std::scoped_lock lock(mutex);
        lines.emplace_back(line);
      });
  ASSERT_TRUE(child) << child.error().ToString();
  ASSERT_EQ(child->Wait(10s), 0);  // returns once stderr is read to its end
  const std::scoped_lock lock(mutex);
  EXPECT_EQ(lines, (std::vector<std::string>{"first", "second", "unfinished"}));
  EXPECT_EQ(child->ErrorTail(), "first\r\nsecond\nunfinished");
}

TEST(ChildProcess, KillsAndReportsTheCode) {
  ChildProcess child = Spawn({"sleep", "60000"});
  EXPECT_TRUE(child.IsAlive());
  EXPECT_EQ(child.Wait(20ms), std::nullopt);
  const int code = child.Kill();
  EXPECT_NE(code, 0);
  EXPECT_FALSE(child.IsAlive());
  EXPECT_EQ(child.Kill(), code);  // once dead, the code again and no second kill
}

TEST(ChildProcess, FailsToWriteToAChildThatExitedInsteadOfDying) {
  ChildProcess child = Spawn({"exit", "0"});
  ASSERT_EQ(child.Wait(10s), 0);
  const Expected<void> written = child.WriteLine("anyone there?");
  ASSERT_FALSE(written);
  EXPECT_EQ(written.error().code, ErrorCode::kIo);
}

TEST(ChildProcess, KillsARunningChildWhenDestroyed) {
  const auto start = std::chrono::steady_clock::now();
  {
    const ChildProcess child = Spawn({"sleep", "60000"});
  }
  EXPECT_LT(std::chrono::steady_clock::now() - start, 20s);
}

TEST(ChildProcess, MovesWithoutDisturbingTheChild) {
  ChildProcess first = Spawn({"echo"});
  ChildProcess second = std::move(first);
  EXPECT_EQ(EchoBack(second, "still here"), "still here");
}

TEST(SpawnDetached, StartsAChildThatRunsOnItsOwn) {
  const testing::TempDir temp;
  const std::filesystem::path marker = temp.Path() / "detached.txt";
  const Expected<int> pid = SpawnDetached(Child({"touch", marker.string()}));
  ASSERT_TRUE(pid) << pid.error().ToString();
  EXPECT_GT(*pid, 0);
  for (int i = 0; i < 1000 && !std::filesystem::exists(marker); ++i) {
    std::this_thread::sleep_for(10ms);
  }
  EXPECT_TRUE(std::filesystem::exists(marker));
}

TEST(SpawnDetached, ReportsAMissingProgram) {
  const Expected<int> pid = SpawnDetached(
      {.program = (std::filesystem::path(DSB_PROCESS_TEST_CHILD).parent_path() / "no-such-program")
                      .string()});
  ASSERT_FALSE(pid);
  EXPECT_EQ(pid.error().code, ErrorCode::kNotFound);
}

}  // namespace
}  // namespace dsb
