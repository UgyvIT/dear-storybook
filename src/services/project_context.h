#pragma once

#include "dsb/core/host_adapter.h"
#include "dsb/core/registry.h"
#include "dsb/services/project_config.h"

namespace dsb::services {

/// What the services that touch baselines work with. Every pointer is set and outlives the
/// call.
struct ProjectContext {
  const Registry* registry = nullptr;
  HostAdapter* adapter = nullptr;
  const ProjectConfig* config = nullptr;
};

}  // namespace dsb::services
