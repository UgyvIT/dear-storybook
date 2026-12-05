#include "cpp_scope.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstddef>
#include <format>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

#include "dsb/base/strings.h"

namespace dsb::describe::detail {
namespace {

constexpr std::array<std::string_view, 3> kAnonymousSpellings{
    "{anonymous}", "(anonymous namespace)", "`anonymous namespace'"};

bool IsAnonymous(std::string_view segment) {
  return std::ranges::find(kAnonymousSpellings, segment) != kAnonymousSpellings.end();
}

bool IsIdentifier(std::string_view segment) {
  if (segment.empty() || std::isdigit(static_cast<unsigned char>(segment.front())) != 0) {
    return false;
  }
  return std::ranges::all_of(
      segment, [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; });
}

Unexpected<Error> Unsupported(std::string_view qualified, std::string_view reason) {
  return MakeError(ErrorCode::kUnsupported,
                   std::format("Cannot write code for props of type '{}': {}", qualified, reason),
                   std::string(qualified));
}

// Splits at every "::"; template arguments were refused before, so none hides inside.
std::vector<std::string_view> Segments(std::string_view qualified) {
  std::vector<std::string_view> segments;
  std::size_t start = 0;
  for (std::size_t colons = qualified.find("::"); colons != std::string_view::npos;
       colons = qualified.find("::", start)) {
    segments.push_back(qualified.substr(start, colons - start));
    start = colons + 2;
  }
  segments.push_back(qualified.substr(start));
  return segments;
}

// Runs of named namespaces joined with "::", anonymous ones as "".
std::vector<std::string> Groups(const std::vector<std::string>& namespaces) {
  std::vector<std::string> groups;
  for (const std::string& name : namespaces) {
    if (name.empty() || groups.empty() || groups.back().empty()) {
      groups.push_back(name);
    } else {
      groups.back() += "::" + name;
    }
  }
  return groups;
}

}  // namespace

Expected<CppScope> SplitQualifiedName(std::string_view qualified) {
  if (Trim(qualified).empty()) {
    return Unsupported(qualified, "the type has no name");
  }
  if (qualified.find('<') != std::string_view::npos) {
    return Unsupported(
        qualified, "template instantiations and unnamed types cannot be named from a namespace");
  }
  std::vector<std::string_view> segments = Segments(qualified);
  CppScope scope;
  scope.type_name = std::string(segments.back());
  segments.pop_back();
  if (!IsIdentifier(scope.type_name)) {
    return Unsupported(qualified, "it is not a plain type name");
  }
  scope.namespaces.reserve(segments.size());
  for (const std::string_view segment : segments) {
    if (IsAnonymous(segment)) {
      scope.namespaces.emplace_back();
    } else if (IsIdentifier(segment)) {
      scope.namespaces.emplace_back(segment);
    } else {
      return Unsupported(qualified, "a type declared inside a function cannot be named outside it");
    }
  }
  return scope;
}

std::string OpenNamespaces(const std::vector<std::string>& namespaces) {
  std::string lines;
  for (const std::string& group : Groups(namespaces)) {
    lines += group.empty() ? "namespace {\n" : std::format("namespace {} {{\n", group);
  }
  return lines;
}

std::string CloseNamespaces(const std::vector<std::string>& namespaces) {
  std::string lines;
  for (const std::string& group : Groups(namespaces) | std::views::reverse) {
    lines += group.empty() ? "}  // namespace\n" : std::format("}}  // namespace {}\n", group);
  }
  return lines;
}

}  // namespace dsb::describe::detail
