#include "dsb/mcp/skill.h"

#include <format>
#include <string>
#include <string_view>

#include <nlohmann/json.hpp>

namespace dsb::mcp {

std::string SkillUri(std::string_view name, std::string_view path) {
  return std::format("skill://{}/{}", name, path);
}

std::string SkillMarkdown(const Skill& skill) {
  // A JSON string is a valid YAML double-quoted scalar: any description stays one value, and
  // a name such as "true", "null" or "123" stays a string.
  return std::format("---\nname: {}\ndescription: {}\n---\n\n{}", nlohmann::json(skill.name).dump(),
                     nlohmann::json(skill.description).dump(), skill.body);
}

}  // namespace dsb::mcp
