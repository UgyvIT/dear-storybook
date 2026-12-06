#pragma once

#include "app_context.h"
#include "compact/bottom_sheet.h"

namespace dsb::app_ui {

/// The compact layout's mode sheet: what the desktop toolbar's pills and the canvas toolbar's
/// background pick, and the workbench's appearance and interface size, one row each, sized
/// for a finger. Every change applies at once; tapping beside the sheet closes it.
class ModeSheet {
 public:
  void Open() noexcept { sheet_.Open(); }
  [[nodiscard]] bool IsOpen() const noexcept { return sheet_.IsOpen(); }

  /// The sheet, while it is open.
  void Draw(const AppContext& app);

 private:
  BottomSheet sheet_;
};

}  // namespace dsb::app_ui
