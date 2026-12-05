#pragma once

#include "dsb/describe/field.h"

#include "control_context.h"

namespace dsb::controls {

/// An optional: a "set" checkbox that engages it at the element's default value or clears it.
/// An engaged scalar is edited beside the checkbox; an engaged container gets nested rows.
void DrawOptionalRows(const describe::Field& field, const DrawContext& ctx,
                      const ElementSlot* slot);

}  // namespace dsb::controls
