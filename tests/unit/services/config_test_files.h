#pragma once

#include <filesystem>
#include <string_view>

#include <gtest/gtest.h>

#include "dsb/base/file_io.h"

namespace dsb::services::testing {

/// Writes `text` to `path`, creating its directories; the test fails if that does not work.
inline void WriteFile(const std::filesystem::path& path, std::string_view text) {
  ASSERT_TRUE(WriteFileAtomic(path, text)) << path;
}

}  // namespace dsb::services::testing
