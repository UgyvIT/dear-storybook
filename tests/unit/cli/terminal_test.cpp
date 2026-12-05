#include "terminal.h"

#include <gtest/gtest.h>

namespace dsb::cli {
namespace {

TEST(ShouldColour, ColoursATerminal) {
  EXPECT_TRUE(ShouldColour({.is_terminal = true}));
  EXPECT_TRUE(ShouldColour({.is_terminal = true, .term = "xterm-256color"}));
}

TEST(ShouldColour, LeavesFilesAndPipesPlain) {
  EXPECT_FALSE(ShouldColour({.is_terminal = false, .term = "xterm-256color"}));
}

TEST(ShouldColour, HonoursNoColorWhateverItsValue) {
  EXPECT_FALSE(ShouldColour({.is_terminal = true, .no_color = "1"}));
  EXPECT_FALSE(ShouldColour({.is_terminal = true, .no_color = "false"}));
}

TEST(ShouldColour, LeavesADumbTerminalPlain) {
  EXPECT_FALSE(ShouldColour({.is_terminal = true, .term = "dumb"}));
}

}  // namespace
}  // namespace dsb::cli
