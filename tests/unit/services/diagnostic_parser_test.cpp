// ParseDiagnostics over output as GCC, Clang, MSVC, the linkers and CMake print it.

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "dsb/services/build_runner.h"

namespace dsb::services {
namespace {

using Diagnostics = std::vector<Diagnostic>;

Diagnostic Error(std::string file, int line, int column, std::string message) {
  return {.file = std::move(file),
          .line = line,
          .column = column,
          .severity = "error",
          .message = std::move(message)};
}

TEST(ParseDiagnostics, ReadsGccWithItsNotesAndWithoutColumns) {
  const std::string output =
      R"([3/9] Building CXX object stories/CMakeFiles/demo.dir/Badge.stories.cpp.o
FAILED: stories/CMakeFiles/demo.dir/Badge.stories.cpp.o
/usr/bin/c++ -std=c++20 -c Badge.stories.cpp
In file included from /src/stories/Badge.stories.cpp:3:
/src/ui/Badge.h: In function 'void ui::Badge(BadgeProps&)':
/src/ui/Badge.h:12:5: error: 'Txt' was not declared in this scope; did you mean 'Text'?
   12 |     Txt(props.text);
      |     ^~~
/src/ui/Badge.h:8:6: note: 'Text' declared here
/src/ui/Badge.cpp:40: warning: ignoring return value
ninja: build stopped: subcommand failed.
)";
  EXPECT_EQ(ParseDiagnostics(output),
            (Diagnostics{Error("/src/ui/Badge.h", 12, 5,
                               "'Txt' was not declared in this scope; did you mean 'Text'?"),
                         {.file = "/src/ui/Badge.h",
                          .line = 8,
                          .column = 6,
                          .severity = "note",
                          .message = "'Text' declared here"},
                         {.file = "/src/ui/Badge.cpp",
                          .line = 40,
                          .column = 0,
                          .severity = "warning",
                          .message = "ignoring return value"}}));
}

TEST(ParseDiagnostics, ReadsClangThroughItsColoursAndFatalErrors) {
  const std::string output =
      "\x1b[1m/src/Card.cpp:7:10: \x1b[0m\x1b[0;1;31mfatal error: \x1b[0m\x1b[1m'ui/Crad.h' "
      "file not found\x1b[0m\n";
  EXPECT_EQ(ParseDiagnostics(output),
            (Diagnostics{Error("/src/Card.cpp", 7, 10, "'ui/Crad.h' file not found")}));
}

// GCC with -fdiagnostics-urls=always links the option's name to its docs, closing the link
// with ESC backslash, or with BEL when GCC_URLS=bel.
TEST(ParseDiagnostics, ReadsGccThroughTheLinksAroundItsOptions) {
  const std::string link = "\x1b]8;;https://gcc.gnu.org/onlinedocs/gcc/Warning-Options.html";
  const std::string output = "/src/Card.cpp:3:5: warning: unused variable 'x' [" + link
                             + "\x1b\\-Wunused-variable"
                             + "\x1b]8;;\x1b\\]\n/src/Card.cpp:4:5: error: unused variable 'y' ["
                             + link + "\x07-Werror\x1b]8;;\x07]\n";
  Diagnostic warning = Error("/src/Card.cpp", 3, 5, "unused variable 'x' [-Wunused-variable]");
  warning.severity = "warning";
  EXPECT_EQ(ParseDiagnostics(output),
            (Diagnostics{warning, Error("/src/Card.cpp", 4, 5, "unused variable 'y' [-Werror]")}));
}

// A build script that colours its own lines with tput: its reset, "tput sgr0", is ESC ( B and
// then a colour, and it used to keep the ESC ( B in front of the file name.
TEST(ParseDiagnostics, ReadsThroughTheEscapesOfABuildScript) {
  EXPECT_EQ(ParseDiagnostics("\x1b(B\x1b[m/src/Card.cpp:7:10: error: expected ';'\n"),
            (Diagnostics{Error("/src/Card.cpp", 7, 10, "expected ';'")}));
}

TEST(ParseDiagnostics, ReadsWindowsPathsInGccFormat) {
  EXPECT_EQ(ParseDiagnostics("C:\\src\\Card.cpp:7:10: error: expected ';'\r\n"),
            (Diagnostics{Error("C:\\src\\Card.cpp", 7, 10, "expected ';'")}));
}

TEST(ParseDiagnostics, ReadsMsvcAndItsLinker) {
  const std::string output = R"txt(Badge.cpp
C:\src\ui\Badge.cpp(12,5): error C2065: 'Txt': undeclared identifier
C:\src\ui\Badge.cpp(30): warning C4996: 'strcpy': This function may be unsafe.
demo.obj : error LNK2019: unresolved external symbol "void __cdecl ui::Badge(void)"
demo.exe : fatal error LNK1120: 1 unresolved externals
)txt";
  EXPECT_EQ(
      ParseDiagnostics(output),
      (Diagnostics{Error("C:\\src\\ui\\Badge.cpp", 12, 5, "C2065: 'Txt': undeclared identifier"),
                   {.file = "C:\\src\\ui\\Badge.cpp",
                    .line = 30,
                    .column = 0,
                    .severity = "warning",
                    .message = "C4996: 'strcpy': This function may be unsafe."},
                   Error("demo.obj", 0, 0,
                         "LNK2019: unresolved external symbol \"void __cdecl ui::Badge(void)\""),
                   Error("demo.exe", 0, 0, "LNK1120: 1 unresolved externals")}));
}

TEST(ParseDiagnostics, ReadsTheGnuLinker) {
  const std::string output = R"(/usr/bin/ld: CMakeFiles/demo.dir/main.cpp.o: in function `main':
main.cpp:(.text+0x1a): undefined reference to `ui::Badge(ui::BadgeProps&)'
/usr/bin/ld: Card.cpp:41: undefined reference to `ui::Frame()'
collect2: error: ld returned 1 exit status
)";
  EXPECT_EQ(
      ParseDiagnostics(output),
      (Diagnostics{Error("main.cpp", 0, 0, "undefined reference to `ui::Badge(ui::BadgeProps&)'"),
                   Error("Card.cpp", 41, 0, "undefined reference to `ui::Frame()'"),
                   Error("", 0, 0, "collect2: ld returned 1 exit status")}));
}

TEST(ParseDiagnostics, ReadsAppleLdAndLld) {
  const std::string output = R"txt(Undefined symbols for architecture arm64:
  "ui::Badge()", referenced from:
ld.lld: error: undefined symbol: ui::Frame()
clang++: error: linker command failed with exit code 1 (use -v to see invocation)
)txt";
  EXPECT_EQ(ParseDiagnostics(output),
            (Diagnostics{Error("", 0, 0, "Undefined symbols for architecture arm64"),
                         Error("", 0, 0, "ld.lld: undefined symbol: ui::Frame()"),
                         Error("", 0, 0,
                               "clang++: linker command failed with exit code 1 (use -v to see "
                               "invocation)")}));
}

TEST(ParseDiagnostics, ReadsCMakeErrorsWithTheirMessage) {
  const std::string output = R"(CMake Error at examples/demo/CMakeLists.txt:12 (add_library):
  Cannot find source file:

    ui/Crad.cpp
)";
  EXPECT_EQ(
      ParseDiagnostics(output),
      (Diagnostics{Error("examples/demo/CMakeLists.txt", 12, 0, "Cannot find source file:")}));
}

TEST(ParseDiagnostics, ReportsEachDiagnosticOnce) {
  const std::string line = "/src/a.h:1:2: error: boom\n";
  EXPECT_EQ(ParseDiagnostics(line + "unrelated\n" + line).size(), 1U);
}

TEST(ParseDiagnostics, IgnoresOrdinaryBuildChatter) {
  EXPECT_TRUE(ParseDiagnostics("[1/2] Building CXX object a.o\n"
                               "In file included from /src/a.cpp:3:\n"
                               "-- Configuring done (0.1s)\n"
                               "ninja: no work to do.\n"
                               "Errors: none, warnings: none\n")
                  .empty());
}

// A template error can print one line of hundreds of kilobytes; reading it must not exhaust the
// stack (a backtracking regex recurses about once per character).
TEST(ParseDiagnostics, ReadsAVeryLongLine) {
  const std::string type = "std::vector<" + std::string(400'000, 'T') + ">";
  const Diagnostics diagnostics =
      ParseDiagnostics("/src/a.cpp:3:7: error: no matching function for " + type + "\n" + type
                       + " note-free noise\n");
  ASSERT_EQ(diagnostics.size(), 1U);
  EXPECT_EQ(diagnostics[0].line, 3);
  EXPECT_EQ(diagnostics[0].message.size(),
            std::string("no matching function for ").size() + type.size());
}

TEST(ParseDiagnostics, KeepsErrorsFirstWhenThereAreTooMany) {
  std::string output;
  for (std::size_t i = 0; i < kMaxDiagnostics; ++i) {
    output += "/src/a.cpp:" + std::to_string(i + 1) + ":1: warning: noisy\n";
  }
  output += "/src/b.cpp:9:1: error: the one that matters\n";
  const Diagnostics diagnostics = ParseDiagnostics(output);
  ASSERT_EQ(diagnostics.size(), kMaxDiagnostics);
  EXPECT_EQ(diagnostics.back(), Error("/src/b.cpp", 9, 1, "the one that matters"));
  EXPECT_EQ(diagnostics.front().line, 1);
}

}  // namespace
}  // namespace dsb::services
