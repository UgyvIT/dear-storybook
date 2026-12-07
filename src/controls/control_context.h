#pragma once

#include <cstddef>
#include <utility>

#include "dsb/base/json.h"
#include "dsb/controls/controls.h"
#include "dsb/describe/arg_buffers.h"
#include "dsb/describe/field.h"

namespace dsb::controls {

/// What every row of one DrawControls call shares. The pointers are never null.
struct DrawContext {
  const describe::FieldTree* tree = nullptr;      ///< The edited args, for structural edits.
  const describe::FieldTree* defaults = nullptr;  ///< The same props type at its defaults.
  describe::ArgBuffers* buffers = nullptr;
  const ControlsOptions* options = nullptr;
  ControlsResult* result = nullptr;

  /// The field at the same path in the defaults, or null. An optional's value has the
  /// optional's path: for the value, it is the default's engaged value.
  [[nodiscard]] const describe::Field* DefaultOf(const describe::Field& field) const {
    const describe::Field* found = defaults->Find(field.path);
    while (found != nullptr && found->kind != field.kind
           && found->kind == describe::FieldKind::kOptional && !found->children.empty()) {
      found = &found->children.front();
    }
    return found;
  }
  /// Records a structural edit; the first one of a frame wins, as the tree is stale after it.
  void Edit(Json args) const {
    if (!result->structural_edit) {
      result->structural_edit = std::move(args);
    }
  }
};

/// The list element a row stands for: it gets a drag handle and a remove button.
struct ElementSlot {
  const describe::Field* list = nullptr;  ///< Never null.
  std::size_t index = 0;
};

}  // namespace dsb::controls
