#pragma once

// MCP skills, the "io.modelcontextprotocol/skills" extension: a folder of Markdown that a
// client indexes by name and description and reads only when a task needs it. The server
// lists each skill with skills/list, as a manifest of its files with their sizes and SHA-256
// digests, and serves the files through resources/read at skill://<name>/<path>. Filesystem
// clients such as mcpfs show them as skills/<name>/SKILL.md and so on, and check every file
// they read against its manifest entry.

#include <string>
#include <string_view>
#include <vector>

namespace dsb::mcp {

/// The capability key under which initialize and server/discover advertise skills.
inline constexpr std::string_view kSkillsExtension = "io.modelcontextprotocol/skills";

/// A file of a skill besides its SKILL.md, such as a reference SKILL.md links to.
struct SkillFile {
  /// Relative to the skill's root, with '/' separators, e.g. "references/tools.md". Not
  /// "SKILL.md", not absolute, and without "." or ".." segments. Segments hold only letters,
  /// digits, '-', '.', '_' and '~', which a URI holds as themselves.
  std::string path;
  /// The file's text, UTF-8.
  std::string text;
  /// MIME type; "text/markdown" when empty.
  std::string mime_type{};
};

/// One skill.
struct Skill {
  /// Lowercase letters, digits and hyphens, e.g. "dearstorybook"; also the URI's authority.
  std::string name;
  /// What the skill is for and when to load it, for the client's index. One line of UTF-8.
  std::string description;
  /// SKILL.md after its front matter, which the server writes from the name and description.
  std::string body;
  /// More files, in the order the manifest lists them.
  std::vector<SkillFile> files{};
};

/// "skill://<name>/<path>".
[[nodiscard]] std::string SkillUri(std::string_view name, std::string_view path);

/// The skill's SKILL.md: YAML front matter with its name and description, then its body.
[[nodiscard]] std::string SkillMarkdown(const Skill& skill);

}  // namespace dsb::mcp
