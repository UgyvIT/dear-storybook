#include <utility>
#include <vector>

#include "dsb/mcp_tools/workbench_tools.h"

#include "tools.h"

namespace dsb::mcp_tools {
namespace {

// The tools in the order clients list them: discovery first, as a model explores, then
// drawing.
std::vector<mcp::Tool> ReadTools(const services::WorkbenchService& service) {
  std::vector<mcp::Tool> tools;
  tools.push_back(ListComponentsTool(service));
  tools.push_back(ListStoriesTool(service));
  tools.push_back(GetStoryTool(service));
  tools.push_back(RenderTool(service));
  tools.push_back(RenderMatrixTool(service));
  return tools;
}

}  // namespace

Expected<void> RegisterWorkbench(mcp::Server& server, const services::WorkbenchService& service,
                                 const WorkbenchToolOptions& /*options*/) {
  for (mcp::Tool& tool : ReadTools(service)) {
    if (Expected<void> added = server.AddTool(std::move(tool)); !added) {
      return added;
    }
  }
  return {};
}

}  // namespace dsb::mcp_tools
