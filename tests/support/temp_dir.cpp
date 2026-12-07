#include "support/temp_dir.h"

#include <filesystem>
#include <format>
#include <random>
#include <system_error>
#include <utility>

namespace dsb::testing {

TempDir::TempDir() {
  std::random_device device;
  const std::filesystem::path base = std::filesystem::temp_directory_path();
  // Why the last attempt failed: its name was taken, unless no directory could be made there.
  std::error_code failure = std::make_error_code(std::errc::file_exists);
  for (int attempt = 0; attempt < 16; ++attempt) {
    std::filesystem::path candidate =
        base / std::format("dsb-test-{:08x}{:08x}", device(), device());
    std::error_code error;
    if (std::filesystem::create_directory(candidate, error)) {
      path_ = std::move(candidate);
      return;
    }
    if (error) {
      failure = error;
    }
  }
  throw std::filesystem::filesystem_error("Cannot create a temporary test directory", base,
                                          failure);
}

TempDir::~TempDir() {
  std::error_code ignored;
  std::filesystem::remove_all(path_, ignored);
}

}  // namespace dsb::testing
