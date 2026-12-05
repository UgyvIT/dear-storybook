#pragma once

#include "control_context.h"

namespace dsb::controls {

inline constexpr float kHandleWidth = 12.0F;
inline constexpr float kHandleGap = 4.0F;  ///< Between the handle and the label.

/// The drag handle of a list element: drag it onto another element of the same list, or
/// press Ctrl+Up / Ctrl+Down while it has focus, to move the element there.
void DrawHandle(const ElementSlot& slot, const DrawContext& ctx);

/// Makes the last item a drop target for elements of the same list.
void AcceptElementDrop(const ElementSlot& slot, const DrawContext& ctx);

/// The button that removes the element.
void DrawRemoveButton(const ElementSlot& slot, const DrawContext& ctx);

}  // namespace dsb::controls
