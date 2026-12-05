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

  /// The field at the same path in the defaults, or null.
  [[nodiscard]] const describe::Field* DefaultOf(const describe::Field& field) const {
    return defaults->Find(field.path);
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
