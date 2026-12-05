#pragma once

#include <string>

#include "dsb/base/expected.h"
#include "dsb/core/registry.h"

namespace dsb::services {

/// The Markdown reference of a component: its name, title, id, props type and function, its
/// doc, the props table (name, type, default, constraints, description) and every story with
/// its id, test settings, doc and the C++ call that reproduces it. What `dearstorybook docs`
/// prints and MCP serves as dsb://components/{id}.
[[nodiscard]] Expected<std::string> ComponentDocsMarkdown(const ComponentEntry& component);

}  // namespace dsb::services
