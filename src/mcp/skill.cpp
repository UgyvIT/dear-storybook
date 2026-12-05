#include "dsb/mcp/skill.h"

#include <format>

#include <nlohmann/json.hpp>

namespace dsb::mcp {

std::string SkillUri(std::string_view name, std::string_view path) {
  return std::format("skill://{}/{}", name, path);
}

std::string SkillMarkdown(const Skill& skill) {
  // A JSON string is a valid YAML double-quoted scalar, so any description stays one value.
  return std::format("---\nname: {}\ndescription: {}\n---\n\n{}", skill.name,
                     nlohmann::json(skill.description).dump(), skill.body);
}

}  // namespace dsb::mcp
