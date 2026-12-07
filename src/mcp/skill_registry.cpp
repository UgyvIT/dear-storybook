#include "skill_registry.h"

#include <algorithm>
#include <format>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>

#include "dsb/base/sha256.h"
#include "dsb/base/strings.h"
#include "dsb/base/utf8.h"

namespace dsb::mcp {
namespace {

constexpr std::string_view kSkillFile = "SKILL.md";
constexpr std::string_view kMarkdown = "text/markdown";

Error Invalid(std::string message) {
  return Error{.code = ErrorCode::kInvalidArgument, .message = std::move(message)};
}

bool IsNameCharacter(char c) noexcept {
  return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-';
}

bool IsValidName(std::string_view name) noexcept {
  return !name.empty() && std::ranges::all_of(name, IsNameCharacter);
}

// A character a URI path holds as itself: what RFC 3986 calls unreserved. Any other, such as
// '#', '?', '%' or a space, a client would read as part of the URI's syntax or encode, and then
// ask for a URI that names no file.
bool IsPathCharacter(char c) noexcept {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-'
         || c == '.' || c == '_' || c == '~';
}

// A relative path of plain segments: no leading or trailing '/', no empty, "." or "..", and
// only characters a URI holds as themselves.
bool IsPlainPath(std::string_view path) {
  if (path.empty()) {
    return false;
  }
  return std::ranges::none_of(Split(path, '/'), [](std::string_view segment) {
    return segment.empty() || segment == "." || segment == ".."
           || !std::ranges::all_of(segment, IsPathCharacter);
  });
}

Expected<void> CheckFiles(const Skill& skill) {
  std::set<std::string_view> paths{kSkillFile};
  for (const SkillFile& file : skill.files) {
    if (!IsPlainPath(file.path)) {
      return Unexpected(
          Invalid(std::format("Skill '{}': '{}' is not a relative path of plain segments "
                              "(letters, digits, '-', '.', '_' and '~')",
                              skill.name, file.path)));
    }
    if (!paths.insert(file.path).second) {
      return Unexpected(
          Invalid(std::format("Skill '{}' has the file '{}' twice, or a file of its "
                              "own named SKILL.md",
                              skill.name, file.path)));
    }
  }
  return {};
}

Json ManifestEntry(const std::string& uri, const std::string& mime_type, const std::string& text) {
  return Json{{"uri", uri},
              {"mimeType", mime_type},
              {"size", text.size()},
              {"digest", "sha256:" + sha256::ToHex(sha256::Hash(text))}};
}

}  // namespace

Expected<void> SkillRegistry::Add(const Skill& skill) {
  if (!IsValidName(skill.name)) {
    return Unexpected(Invalid(std::format(
        "The skill name '{}' must be lowercase letters, digits and hyphens", skill.name)));
  }
  if (skill.description.empty()) {
    return Unexpected(Invalid(std::format("Skill '{}' needs a description", skill.name)));
  }
  if (!utf8::IsValid(skill.description)) {
    return Unexpected(
        Invalid(std::format("Skill '{}' has a description that is not UTF-8", skill.name)));
  }
  if (std::ranges::any_of(skills_, [&](const Entry& entry) { return entry.name == skill.name; })) {
    return Unexpected(Invalid(std::format("A skill named '{}' already exists", skill.name)));
  }
  if (Expected<void> files = CheckFiles(skill); !files) {
    return files;
  }
  Entry entry{.name = skill.name, .description = skill.description, .files = {}};
  entry.files.push_back({.uri = SkillUri(skill.name, kSkillFile),
                         .mime_type = std::string(kMarkdown),
                         .text = SkillMarkdown(skill)});
  for (const SkillFile& file : skill.files) {
    entry.files.push_back(
        {.uri = SkillUri(skill.name, file.path),
         .mime_type = file.mime_type.empty() ? std::string(kMarkdown) : file.mime_type,
         .text = file.text});
  }
  skills_.push_back(std::move(entry));
  return {};
}

Json SkillRegistry::List() const {
  Json list = Json::array();
  for (const Entry& entry : skills_) {
    Json manifest = Json::array();
    for (const File& file : entry.files) {
      manifest.push_back(ManifestEntry(file.uri, file.mime_type, file.text));
    }
    list.push_back(Json{
        {"uri", entry.files.front().uri},
        {"name", entry.name},
        {"description", entry.description},
        {"frontmatter", Json{{"name", entry.name}, {"description", entry.description}}},
        {"resources", std::move(manifest)},
    });
  }
  return Json{{"skills", std::move(list)}};
}

std::optional<ResourceContents> SkillRegistry::Read(std::string_view uri) const {
  for (const Entry& entry : skills_) {
    for (const File& file : entry.files) {
      if (file.uri == uri) {
        return ResourceContents::Text(file.uri, file.mime_type, file.text);
      }
    }
  }
  return std::nullopt;
}

}  // namespace dsb::mcp
