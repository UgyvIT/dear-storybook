#pragma once

#include <string>

namespace dsb::cli {

/// The address of the web page the storybook runs in, without its query, such as
/// "https://example.com/demo_storybook.html"; empty outside a browser.
[[nodiscard]] std::string PageAddress();

}  // namespace dsb::cli
