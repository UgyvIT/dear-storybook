#pragma once

// Requests and results of rendering one story, or one story in a matrix of modes.

#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "dsb/base/error.h"
#include "dsb/base/json.h"
#include "dsb/core/mode_matrix.h"
#include "dsb/harness/action_log.h"
#include "dsb/harness/log_capture.h"
#include "dsb/harness/metrics.h"
#include "dsb/image/image.h"

namespace dsb::services {

/// How a story is set up for rendering. Every member is optional.
struct RenderSetup {
  Json args{};               ///< Partial overrides of the story's args; null keeps them.
  std::string viewport{};    ///< "phone", "800x600" or "auto"; replaces the mode's viewport.
  std::string state{};       ///< Forced states: "hover,focus"; empty: none.
  std::string background{};  ///< A background zone of the host; empty: the story's.
};

struct RenderParams {
  std::string story{};  ///< Story id.
  std::string mode{};   ///< A mode string ("light,compact,150"); empty: the default mode.
  RenderSetup setup{};
  int max_image_side = 0;  ///< The returned image is scaled down to fit; 0 keeps it whole.
};

/// One render: the image with what the story reported while being drawn.
struct RenderResult {
  std::string story{};
  std::string mode{};  ///< The canonical mode string.
  Image image{};       ///< Possibly scaled down; the metrics give the full size.
  harness::StoryMetrics metrics{};
  std::vector<harness::LogEntry> logs{};
  std::vector<harness::ActionRecord> actions{};
  Json args{};  ///< The args the story was drawn with, every field.
};

struct MatrixParams {
  std::string story{};
  /// Mode matrix expressions ("dark,light" or "light,compact;dark,150"). With no expressions
  /// and no axes, the story's test modes.
  std::vector<std::string> modes{};
  ModeAxisLists axes{};    ///< Alternatives added to every expression.
  RenderSetup setup{};     ///< Its viewport must be empty: a matrix's viewports are an axis.
  int columns = 0;         ///< Of the contact sheet; 0: as square as possible.
  int max_image_side = 0;  ///< The sheet is scaled down to fit; 0 keeps it whole.
};

/// One mode of a matrix: its metrics, or why it could not be rendered.
struct MatrixCell {
  std::string mode{};
  std::optional<harness::StoryMetrics> metrics{};
  std::optional<Error> error{};
};

struct MatrixResult {
  std::string story{};
  std::vector<MatrixCell> cells{};
  /// Every mode under its caption, in cell order; a failed mode shows a placeholder.
  Image sheet{};
};

}  // namespace dsb::services
