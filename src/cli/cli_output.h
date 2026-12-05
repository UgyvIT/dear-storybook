#pragma once

#include <filesystem>
#include <string_view>

#include "dsb/base/error.h"
#include "dsb/base/expected.h"

#include "command_context.h"

namespace dsb::cli {

/// Prints "error: <message>" (and the context, when it adds something) to stderr and returns
/// ExitCode::kRuntimeError.
[[nodiscard]] int Fail(const Error& error, const CommandContext& context);

/// `path` resolved against the working directory.
[[nodiscard]] std::filesystem::path ResolvePath(std::string_view path,
                                                const CommandContext& context);

/// Writes `text` to stdout when `output` is empty or "-", else atomically to that file.
[[nodiscard]] Expected<void> WriteText(std::string_view output, std::string_view text,
                                       const CommandContext& context);

}  // namespace dsb::cli
