#include <utility>
#include <vector>

#include "dsb/mcp_tools/workbench_tools.h"

#include "prompts.h"
#include "resources.h"
#include "tools.h"

namespace dsb::mcp_tools {
namespace {

// The tools in the order clients list them, as a model works: explore, draw, test, diagnose.
std::vector<mcp::Tool> ReadTools(const services::WorkbenchService& service) {
  std::vector<mcp::Tool> tools;
  tools.push_back(ListComponentsTool(service));
  tools.push_back(ListStoriesTool(service));
  tools.push_back(GetStoryTool(service));
  tools.push_back(RenderTool(service));
  tools.push_back(RenderMatrixTool(service));
  tools.push_back(RunTestsTool(service));
  tools.push_back(DiffTool(service));
  tools.push_back(GetLogsTool(service));
  return tools;
}

}  // namespace

Expected<void> RegisterWorkbench(mcp::Server& server, const services::WorkbenchService& service,
                                 const WorkbenchToolOptions& options) {
  for (mcp::Tool& tool : ReadTools(service)) {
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
  return {};
}

}  // namespace dsb::mcp_tools
