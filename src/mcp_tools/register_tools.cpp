#include <utility>
#include <vector>

#include "dsb/mcp_tools/workbench_tools.h"

#include "prompts.h"
#include "resources.h"
#include "skill.h"
#include "tools.h"

namespace dsb::mcp_tools {
namespace {

// The tools in the order clients list them, as a model works: explore, draw, test, diagnose,
// show the user, then the write tools when they are allowed.
std::vector<mcp::Tool> Tools(const services::WorkbenchService& service,
                             const WorkbenchToolOptions& options) {
  std::vector<mcp::Tool> tools;
  tools.push_back(ListComponentsTool(service));
  tools.push_back(ListStoriesTool(service));
  tools.push_back(GetStoryTool(service));
  tools.push_back(RenderTool(service));
  tools.push_back(RenderMatrixTool(service));
  tools.push_back(RunTestsTool(service, options));
  tools.push_back(DiffTool(service));
  tools.push_back(GetLogsTool(service));
  if (options.gui) {
    tools.push_back(OpenInGuiTool(service, *options.gui));
  }
  if (options.allow_write) {
    tools.push_back(AcceptBaselineTool(service));
    tools.push_back(SaveStoryTool(service));
  }
  return tools;
}

}  // namespace

Expected<void> RegisterWorkbench(mcp::Server& server, const services::WorkbenchService& service,
                                 const WorkbenchToolOptions& options) {
  for (mcp::Tool& tool : Tools(service, options)) {
    if (Expected<void> added = server.AddTool(std::move(tool)); !added) {
      return added;
    }
  }
  for (mcp::Prompt& prompt : WorkbenchPrompts(service, options)) {
    if (Expected<void> added = server.AddPrompt(std::move(prompt)); !added) {
      return added;
    }
  }
  server.SetResourceProvider(WorkbenchResources(service));
  return server.AddSkill(WorkbenchSkill(service, options));
}

}  // namespace dsb::mcp_tools
