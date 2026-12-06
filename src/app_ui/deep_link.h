#pragma once

// Links that reopen the workbench on one story, in one mode, with some props changed: "Copy
// link" puts one on the clipboard to paste into a bug report or a chat, and whoever opens it
// sees the same thing. Natively the link is a command line; on the web, a URL query.

#include <string>
#include <string_view>

#include <nlohmann/json.hpp>  // DeepLink holds a Json by value

#include "dsb/base/expected.h"
#include "dsb/base/json.h"

namespace dsb::app_ui {

/// What a link reopens. Empty members are left out of the link and leave the workbench's
/// current choice alone when it is opened.
struct DeepLink {
  std::string story{};  ///< A story id: "display-status-badge--warning".
  std::string mode{};   ///< A mode string as ParseMode reads it: "light,compact".
  /// Props overriding the story's args, merged over them like the CLI's --args; a JSON object,
  /// empty for none.
  Json args = Json::object();
};

/// The link as a shell command, such as
/// `demo_storybook gui --story display-status-badge--warning --mode 'light,compact'
/// --args '{"text":"Hi"}'`. Every word that is not plainly safe is single-quoted for POSIX
/// shells, quotes inside included, so the command pastes into a terminal unchanged.
[[nodiscard]] std::string FormatCliLink(const DeepLink& link, std::string_view program);

/// The link as a URL query: "?story=...&mode=...&args=...", every value percent-encoded and
/// the args as compact JSON. Empty when the link has nothing to say.
[[nodiscard]] std::string FormatUrlQuery(const DeepLink& link);

/// Where a link reopens the workbench: natively, through the storybook's command; in a web page,
/// at the page's address.
struct LinkTarget {
  std::string program{};       ///< The storybook's command, such as "demo_storybook".
  std::string page_address{};  ///< "https://example.com/demo_storybook.html"; empty natively.
};

/// The link in the form that opens it where the workbench runs: the page's address followed by
/// FormatUrlQuery in a web page, FormatCliLink with the program otherwise.
[[nodiscard]] std::string FormatLink(const DeepLink& link, const LinkTarget& target);

/// Reads a URL query as FormatUrlQuery writes it, or as a browser hands it over: the leading
/// '?' may be missing, '+' stands for a space, and unknown keys are ignored. A bad percent
/// escape, text that is not UTF-8, or args that are not a JSON object fail with
/// kInvalidArgument naming the key.
[[nodiscard]] Expected<DeepLink> ParseUrlQuery(std::string_view query);

}  // namespace dsb::app_ui
