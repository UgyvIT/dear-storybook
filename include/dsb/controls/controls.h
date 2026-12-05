#pragma once

#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/field.h"

namespace dsb::controls {

struct ControlsOptions {
  float label_width = 0.0F;        ///< Of the label column in pixels; 0: 40% of the width.
  bool show_hidden = false;        ///< Also draw the fields marked hidden().
  bool show_docs_tooltips = true;  ///< Show a field's doc when its label is hovered.
};

/// What the user did in the controls during one frame.
struct ControlsResult {
  bool changed = false;  ///< A value was edited; the props instance holds it already.
};

/// Draws an editor for every field of `current` into the current window: a two-column table,
/// labels on the left, one control per field on the right, chosen by describe::ChooseControl.
/// A dot marks the fields whose value differs from `defaults` (a tree of the same props type);
/// a label's tooltip shows the field's doc. Read-only fields are drawn disabled, hidden ones
/// are skipped. Edits are written straight into the props, view-typed strings through
/// `buffers`; the tree must have been reflected with them. The tree's structure is never
/// changed here, so it stays valid.
ControlsResult DrawControls(const describe::FieldTree& current, const describe::FieldTree& defaults,
                            describe::ArgBuffers& buffers, const ControlsOptions& options = {});

}  // namespace dsb::controls
