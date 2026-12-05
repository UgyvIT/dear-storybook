#pragma once

// The skills a server offers: their manifests for skills/list and their files for
// resources/read.

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/expected.h"
#include "dsb/base/json.h"
#include "dsb/mcp/resource.h"
#include "dsb/mcp/skill.h"

namespace dsb::mcp {

class SkillRegistry {
 public:
  /// Adds `skill`, in listing order. Fails with kInvalidArgument for a malformed name, an
  /// empty description, a file path that is not a plain relative path, a path given twice, or
  /// a name already taken; the registry is unchanged then.
  [[nodiscard]] Expected<void> Add(const Skill& skill);

  [[nodiscard]] bool Empty() const noexcept { return skills_.empty(); }

  /// The skills/list result: {"skills": [...]}, each with its uri (its SKILL.md), name,
  /// description, frontmatter and the manifest of its files (uri, mimeType, size, digest).
  [[nodiscard]] Json List() const;

  /// The file at `uri`, or nullopt when no skill has it.
  [[nodiscard]] std::optional<ResourceContents> Read(std::string_view uri) const;

 private:
  struct File {
    std::string uri;
    std::string mime_type;
    std::string text;
  };
  struct Entry {
    std::string name;
    std::string description;
    std::vector<File> files;  // SKILL.md first
  };

  std::vector<Entry> skills_;
};

}  // namespace dsb::mcp
