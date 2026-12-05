#pragma once

// Everything a story file needs:
//
//     #include <dsb/dsb.h>
//     #include "my/ui/StatusBadge.h"
//
//     static dsb::Component<StatusBadgeProps> kStatusBadge{ ... };

#include "dsb/core/component.h"      // IWYU pragma: export
#include "dsb/core/ctx.h"            // IWYU pragma: export
#include "dsb/core/enum_helpers.h"   // IWYU pragma: export
#include "dsb/core/extra_stories.h"  // IWYU pragma: export
#include "dsb/core/play.h"           // IWYU pragma: export
