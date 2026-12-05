#include "dsb/mcp/resource.h"

#include <algorithm>
#include <utility>

namespace dsb::mcp {
namespace {

bool IsAlphanumeric(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

// A level-1 variable name: no operator in front, no modifier behind (RFC 6570, section 2.3).
bool IsSimpleVariableName(std::string_view name) {
  if (name.empty() || (!IsAlphanumeric(name.front()) && name.front() != '_')) {
    return false;
  }
  return std::ranges::all_of(name,
                             [](char c) { return IsAlphanumeric(c) || c == '_' || c == '.'; });
}

std::optional<int> HexValue(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  return std::nullopt;
}

std::optional<std::string> PercentDecode(std::string_view text) {
  std::string decoded;
  decoded.reserve(text.size());
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (text[i] != '%') {
      decoded += text[i];
      continue;
    }
    if (i + 2 >= text.size()) {  // a complete escape needs two more characters
      return std::nullopt;
    }
    const std::optional<int> high = HexValue(text[i + 1]);
    const std::optional<int> low = HexValue(text[i + 2]);
    if (!high || !low) {
      return std::nullopt;
    }
    decoded += static_cast<char>((*high * 16) + *low);
    i += 2;
  }
  return decoded;
}

// Matches a URI against a template, one literal character or one expression at a time.
class TemplateMatcher {
 public:
  TemplateMatcher(std::string_view uri_template, std::string_view uri)
      : template_(uri_template), uri_(uri) {}

  std::optional<UriVariables> Match() {
    while (t_ < template_.size()) {
      const bool matched = template_[t_] == '{' ? MatchExpression() : MatchLiteral();
      if (!matched) {
        return std::nullopt;
      }
    }
    if (u_ != uri_.size()) {
      return std::nullopt;
    }
    return std::move(variables_);
  }

 private:
  bool MatchLiteral() {
    if (u_ >= uri_.size() || uri_[u_] != template_[t_]) {
      return false;
    }
    ++t_;
    ++u_;
    return true;
  }

  bool MatchExpression() {
    const std::size_t close = template_.find('}', t_);
    if (close == std::string_view::npos) {
      return false;
    }
    const std::string_view name = template_.substr(t_ + 1, close - t_ - 1);
    t_ = close + 1;
    if (!IsSimpleVariableName(name) || (t_ < template_.size() && template_[t_] == '{')) {
      return false;
    }
    const char stop = t_ < template_.size() ? template_[t_] : '/';
    std::size_t end = u_;
    while (end < uri_.size() && uri_[end] != '/' && uri_[end] != stop) {
      ++end;
    }
    std::optional<std::string> value = PercentDecode(uri_.substr(u_, end - u_));
    if (end == u_ || !value) {
      return false;
    }
    variables_.insert_or_assign(std::string(name), std::move(value).value());
    u_ = end;
    return true;
  }

  std::string_view template_;
  std::string_view uri_;
  std::size_t t_ = 0;  // position in the template
  std::size_t u_ = 0;  // position in the URI
  UriVariables variables_;
};

}  // namespace

ResourceContents ResourceContents::Text(std::string uri, std::string mime_type, std::string text) {
  return ResourceContents{
      .uri = std::move(uri), .mime_type = std::move(mime_type), .text = std::move(text)};
}

ResourceContents ResourceContents::Binary(std::string uri, std::string mime_type,
                                          std::vector<std::uint8_t> blob) {
  return ResourceContents{.uri = std::move(uri),
                          .mime_type = std::move(mime_type),
                          .blob = std::move(blob),
                          .binary = true};
}

std::optional<UriVariables> MatchUriTemplate(std::string_view uri_template, std::string_view uri) {
  return TemplateMatcher(uri_template, uri).Match();
}

}  // namespace dsb::mcp
