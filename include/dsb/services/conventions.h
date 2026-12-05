#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace dsb::services {

/// The contract every component follows (props, function, result, Describe, state, stories,
/// tool workflow), as Markdown.
[[nodiscard]] std::string_view ComponentContractMarkdown() noexcept;

/// What dsb://conventions serves: the contract, then the project's own rules from
/// `conventions_file` under "Project conventions". An empty path adds nothing; an unreadable
/// file adds a note saying so, so a misconfigured path is noticed instead of silently
/// dropping the project's rules.
[[nodiscard]] std::string ConventionsMarkdown(const std::filesystem::path& conventions_file);

}  // namespace dsb::services
