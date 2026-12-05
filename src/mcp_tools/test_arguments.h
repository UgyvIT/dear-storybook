#pragma once

// Limits of the testing tools' arguments, shared by their schemas and their readers.

#include <array>
#include <string_view>

namespace dsb::mcp_tools {

/// The test kinds, by the names TestKindName gives them.
inline constexpr std::array<std::string_view, 2> kTestKinds{"smoke", "snapshot"};

/// How many failure images run_tests attaches by default and at most.
inline constexpr long long kDefaultTestImages = 4;
inline constexpr long long kMaxTestImages = 16;

/// How many log messages get_logs returns by default and at most.
inline constexpr long long kDefaultLogLimit = 50;
inline constexpr long long kMaxLogLimit = 1000;

/// The log levels, by the names LogLevelName gives them.
inline constexpr std::array<std::string_view, 5> kLogLevels{"trace", "debug", "info", "warn",
                                                            "error"};

}  // namespace dsb::mcp_tools
