#pragma once

#include <optional>

#include <nlohmann/json.hpp>  // ControlsResult holds a JSON value

#include "dsb/base/json.h"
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
  /// The whole args after an edit that adds or removes fields (a list element, an optional's
  /// value, a container reset). Not applied: the caller resets the instance and applies it with
  /// describe::ReadOnly::kSet (read-only fields keep their values in it), which invalidates the
  /// tree, so it reflects again.
  std::optional<Json> structural_edit;
  bool reset_all = false;  ///< "Reset all" was pressed; the caller resets the instance.
};

/// Draws an editor for every field of `current` into the current window: a two-column table,
/// labels on the left, one control per field on the right, chosen by describe::ChooseControl;
/// groups, optionals with a group and lists get collapsible sections with nested rows, list
/// elements a drag handle (also Ctrl+Up / Ctrl+Down) and a remove button. Below the table,
/// "Reset all", enabled once anything differs from the defaults.
///
/// A dot marks the fields whose value differs from `defaults` (a tree of the same props type),
/// and a button next to it resets that field. A label's tooltip shows the field's doc.
/// Read-only fields are drawn disabled, hidden ones are skipped. Value edits are written
/// straight into the props, view-typed strings through `buffers`; the tree must have been
/// reflected with them. Structural edits are only returned (ControlsResult::structural_edit),
/// so the tree stays valid during the call.
ControlsResult DrawControls(const describe::FieldTree& current, const describe::FieldTree& defaults,
                            describe::ArgBuffers& buffers, const ControlsOptions& options = {});

}  // namespace dsb::controls
