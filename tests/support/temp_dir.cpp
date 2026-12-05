#include "support/temp_dir.h"

#include <format>
#include <random>
#include <system_error>

namespace dsb::testing {

TempDir::TempDir() {
  std::random_device device;
  const std::filesystem::path base = std::filesystem::temp_directory_path();
  for (int attempt = 0; attempt < 16; ++attempt) {
    std::filesystem::path candidate =
        base / std::format("dsb-test-{:08x}{:08x}", device(), device());
    std::error_code error;
    if (std::filesystem::create_directory(candidate, error)) {
      path_ = std::move(candidate);
      return;
    }
  }
  throw std::filesystem::filesystem_error("Cannot create a temporary test directory", base,
                                          std::make_error_code(std::errc::file_exists));
}

TempDir::~TempDir() {
  std::error_code ignored;
  std::filesystem::remove_all(path_, ignored);
}

}  // namespace dsb::testing
