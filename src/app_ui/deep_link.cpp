#include "deep_link.h"

#include <algorithm>
#include <format>
#include <optional>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/strings.h"
#include "dsb/base/utf8.h"

namespace dsb::app_ui {
namespace {

constexpr std::string_view kHexDigits = "0123456789ABCDEF";

bool IsAsciiAlphanumeric(char c) noexcept {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

// Characters no POSIX shell treats specially anywhere in a word. Commas and '=' are left out
// on purpose: they are harmless to most shells but not to all (zsh expands a leading '='), and
// quoting them costs nothing.
bool IsShellSafe(char c) noexcept {
  return IsAsciiAlphanumeric(c) || c == '-' || c == '_' || c == '.' || c == '/' || c == ':'
         || c == '+';
}

// Characters a URL query may carry literally (RFC 3986: unreserved, plus ',', ':', '/' and
// '@', which keep mode strings and story paths readable).
bool IsQuerySafe(char c) noexcept {
  return IsAsciiAlphanumeric(c) || c == '-' || c == '.' || c == '_' || c == '~' || c == ','
         || c == ':' || c == '/' || c == '@';
}

// `word` as one shell word: as it is when plainly safe, otherwise in single quotes, inside
// which only the quote itself needs care ("'" ends the quoting, "\'" adds one, "'" resumes).
std::string ShellQuote(std::string_view word) {
  if (!word.empty() && std::ranges::all_of(word, IsShellSafe)) {
    return std::string(word);
  }
  std::string quoted = "'";
  for (const char c : word) {
    quoted += c == '\'' ? std::string_view(R"('\'')") : std::string_view(&c, 1);
  }
  quoted += '\'';
  return quoted;
}

std::string PercentEncode(std::string_view text) {
  std::string encoded;
  encoded.reserve(text.size());
  for (const char c : text) {
    if (IsQuerySafe(c)) {
      encoded += c;
      continue;
    }
    const auto byte = static_cast<unsigned char>(c);
    encoded += '%';
    encoded += kHexDigits[byte >> 4U];
    encoded += kHexDigits[byte & 0x0FU];
  }
  return encoded;
}

// The value of one hex digit, either case.
std::optional<unsigned> HexValue(char c) noexcept {
  const char upper = c >= 'a' && c <= 'f' ? static_cast<char>(c - 'a' + 'A') : c;
  const std::size_t digit = kHexDigits.find(upper);
  if (digit == std::string_view::npos) {
    return std::nullopt;
  }
  return static_cast<unsigned>(digit);
}

Unexpected<Error> InvalidLink(std::string message, std::string_view key) {
  return MakeError(ErrorCode::kInvalidArgument, std::move(message), std::string(key));
}

// Decodes one query value; '+' is a space, as browsers encode form values.
Expected<std::string> PercentDecode(std::string_view text, std::string_view key) {
  std::string decoded;
  decoded.reserve(text.size());
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] != '%') {
      decoded += text[i] == '+' ? ' ' : text[i];
      continue;
    }
    const std::optional<unsigned> high = i + 1 < text.size() ? HexValue(text[i + 1]) : std::nullopt;
    const std::optional<unsigned> low = i + 2 < text.size() ? HexValue(text[i + 2]) : std::nullopt;
    if (!high || !low) {
      return InvalidLink(
          std::format("Bad percent escape '{}' in the link's {}", text.substr(i, 3), key), key);
    }
    decoded += static_cast<char>((*high << 4U) | *low);
    i += 2;
  }
  if (!utf8::IsValid(decoded)) {
    return InvalidLink(std::format("The link's {} is not UTF-8 text", key), key);
  }
  return decoded;
}

Expected<Json> ParseArgs(std::string_view text) {
  if (text.empty()) {
    return Json::object();
  }
  Expected<Json> args = ParseJson(text);
  if (!args) {
    return InvalidLink("The link's args are not valid JSON: " + args.error().message, "args");
  }
  if (!args->is_object()) {
    return InvalidLink(
        std::format("The link's args must be a JSON object, got {}", JsonTypeName(*args)), "args");
  }
  return args;
}

bool HasArgs(const Json& args) {
  return !args.is_null() && !(args.is_object() && args.empty());
}

// Stores the value of a known key; unknown keys are left alone.
Expected<void> Apply(DeepLink& link, std::string_view key, std::string_view raw) {
  if (key != "story" && key != "mode" && key != "args") {
    return {};
  }
  Expected<std::string> value = PercentDecode(raw, key);
  if (!value) {
    return Unexpected(std::move(value).error());
  }
  if (key == "story") {
    link.story = std::move(*value);
  } else if (key == "mode") {
    link.mode = std::move(*value);
  } else {
    Expected<Json> args = ParseArgs(*value);
    if (!args) {
      return Unexpected(std::move(args).error());
    }
    link.args = std::move(*args);
  }
  return {};
}

}  // namespace

std::string FormatCliLink(const DeepLink& link, std::string_view program) {
  std::vector<std::string> words{ShellQuote(program), "gui"};
  if (!link.story.empty()) {
    words.insert(words.end(), {"--story", ShellQuote(link.story)});
  }
  if (!link.mode.empty()) {
    words.insert(words.end(), {"--mode", ShellQuote(link.mode)});
  }
  if (HasArgs(link.args)) {
    words.insert(words.end(), {"--args", ShellQuote(DumpJson(link.args))});
  }
  return Join(words, " ");
}

std::string FormatUrlQuery(const DeepLink& link) {
  std::vector<std::string> parameters;
  if (!link.story.empty()) {
    parameters.push_back("story=" + PercentEncode(link.story));
  }
  if (!link.mode.empty()) {
    parameters.push_back("mode=" + PercentEncode(link.mode));
  }
  if (HasArgs(link.args)) {
    parameters.push_back("args=" + PercentEncode(DumpJson(link.args)));
  }
  return parameters.empty() ? std::string() : "?" + Join(parameters, "&");
}

std::string FormatLink(const DeepLink& link, const LinkTarget& target) {
  return target.page_address.empty() ? FormatCliLink(link, target.program)
                                     : target.page_address + FormatUrlQuery(link);
}

Expected<DeepLink> ParseUrlQuery(std::string_view query) {
  if (query.starts_with('?')) {
    query.remove_prefix(1);
  }
  DeepLink link;
  for (const std::string_view parameter : Split(query, '&')) {
    const std::size_t equals = parameter.find('=');
    const std::string_view key = parameter.substr(0, equals);
    const std::string_view raw =
        equals == std::string_view::npos ? std::string_view() : parameter.substr(equals + 1);
    if (Expected<void> applied = Apply(link, key, raw); !applied) {
      return Unexpected(std::move(applied).error());
    }
  }
  return link;
}

}  // namespace dsb::app_ui
