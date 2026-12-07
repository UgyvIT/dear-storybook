#include "config_sections.h"

#include <array>
#include <filesystem>
#include <format>
#include <initializer_list>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/strings.h"
#include "dsb/image/image.h"

namespace dsb::services {
namespace {

constexpr long long kMinImageSide = 64;
constexpr long long kMaxImageSide = 8192;
constexpr long long kMaxTimeoutSec = 24LL * 60 * 60;
// Every pixel of the largest image a story is drawn into, as a story's own limit may allow.
constexpr long long kMaxDiffPixels = static_cast<long long>(kMaxImageExtent) * kMaxImageExtent;

constexpr std::array<std::string_view, 4> kDiffKeys{"threshold", "ignoreAntialiasing",
                                                    "maxDiffRatio", "maxDiffPixels"};
constexpr std::array<std::string_view, 3> kBuildKeys{"command", "cwd", "timeoutSec"};
constexpr std::array<std::string_view, 1> kMcpKeys{"imageMaxSide"};

Unexpected<Error> OutOfRange(const JsonObjectReader& reader, std::string_view key,
                             std::string_view rule) {
  const std::string pointer = reader.PointerTo(key);
  return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                          .message = std::format("'{}' {}", pointer, rule),
                          .context = pointer});
}

Expected<void> ReadFraction(const JsonObjectReader& reader, std::string_view key, double& value) {
  const Expected<double> read = reader.Number(key, value);
  if (!read) {
    return Unexpected(read.error());
  }
  if (*read < 0.0 || *read > 1.0) {
    return OutOfRange(reader, key, "must be between 0 and 1");
  }
  value = *read;
  return {};
}

Expected<void> ReadInt(const JsonObjectReader& reader, std::string_view key, long long min,
                       long long max, int& value) {
  const Expected<long long> read = reader.Int(key, value);
  if (!read) {
    return Unexpected(read.error());
  }
  if (*read < min || *read > max) {
    return OutOfRange(reader, key, std::format("must be between {} and {}", min, max));
  }
  value = static_cast<int>(*read);
  return {};
}

Expected<void> ReadBool(const JsonObjectReader& reader, std::string_view key, bool& value) {
  const Expected<bool> read = reader.Bool(key, value);
  if (!read) {
    return Unexpected(read.error());
  }
  value = *read;
  return {};
}

// Runs `read` on the root member `key` when it is present and a valid object.
template <class Read>
Expected<void> WithSection(const Json& root, std::string_view key,
                           std::span<const std::string_view> known, const Read& read) {
  const auto found = root.find(key);
  if (found == root.end()) {
    return {};
  }
  const Expected<JsonObjectReader> reader =
      JsonObjectReader::Strict(*found, known, JsonPointerAppend("", key));
  if (!reader) {
    return Unexpected(reader.error());
  }
  return read(*reader);
}

// The first failure of `steps`, which have all run.
Expected<void> FirstFailure(std::initializer_list<Expected<void>> steps) {
  for (const Expected<void>& step : steps) {
    if (!step) {
      return step;
    }
  }
  return {};
}

}  // namespace

Expected<void> ReadPath(const JsonObjectReader& reader, std::string_view key,
                        const std::filesystem::path& base, std::filesystem::path& path) {
  if (!reader.Has(key)) {
    return {};
  }
  const Expected<std::string> text = reader.String(key, "");
  if (!text) {
    return Unexpected(text.error());
  }
  path = text->empty() ? std::filesystem::path() : (base / *text).lexically_normal();
  return {};
}

Expected<void> ReadDiffSection(const Json& root, DiffOptions& diff) {
  return WithSection(root, "diff", kDiffKeys, [&](const JsonObjectReader& reader) {
    DiffOptions read = diff;
    Expected<void> status =
        FirstFailure({ReadFraction(reader, "threshold", read.threshold),
                      ReadBool(reader, "ignoreAntialiasing", read.ignore_antialiasing),
                      ReadFraction(reader, "maxDiffRatio", read.max_diff_ratio),
                      ReadInt(reader, "maxDiffPixels", 0, kMaxDiffPixels, read.max_diff_pixels)});
    if (status) {
      diff = read;
    }
    return status;
  });
}

Expected<void> ReadBuildSection(const Json& root, const std::filesystem::path& base,
                                BuildConfig& build) {
  return WithSection(
      root, "build", kBuildKeys, [&](const JsonObjectReader& reader) -> Expected<void> {
        Expected<std::vector<std::string>> command = reader.StringArray("command");
        if (!command) {
          return Unexpected(std::move(command).error());
        }
        // Blank, the program would be refused only by each reload, without naming the setting.
        if (!command->empty() && Trim(command->front()).empty()) {
          return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                                  .message = "'/build/command/0' must name the program to run",
                                  .context = "/build/command/0"});
        }
        BuildConfig read = build;
        read.command = std::move(command).value();
        Expected<void> status =
            FirstFailure({ReadPath(reader, "cwd", base, read.cwd),
                          ReadInt(reader, "timeoutSec", 1, kMaxTimeoutSec, read.timeout_sec)});
        // Empty, the build would run wherever the server was started.
        if (status && read.cwd.empty()) {
          return Unexpected(Error{.code = ErrorCode::kInvalidArgument,
                                  .message = "'/build/cwd' must name a directory; leave it out "
                                             "for the project root",
                                  .context = "/build/cwd"});
        }
        if (status) {
          build = std::move(read);
        }
        return status;
      });
}

Expected<void> ReadMcpSection(const Json& root, int& image_max_side) {
  return WithSection(root, "mcp", kMcpKeys, [&](const JsonObjectReader& reader) {
    return ReadInt(reader, "imageMaxSide", kMinImageSide, kMaxImageSide, image_max_side);
  });
}

}  // namespace dsb::services
