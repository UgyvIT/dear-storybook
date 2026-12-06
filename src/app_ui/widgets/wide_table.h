#pragma once

#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include <imgui.h>

namespace dsb::app_ui {

/// How wide a piece of text is: on one line, and its widest word, which a column cannot be
/// narrower than without breaking the word.
struct TextExtent {
  float line = 0.0F;
  float word = 0.0F;
};

/// `text` in `font` at `size` unscaled pixels, as FontScope takes them; words are split at
/// spaces and line breaks.
[[nodiscard]] TextExtent MeasureWords(ImFont* font, float size, std::string_view text);

/// One column of a WideTable, in pixels of content (the cell padding comes on top).
struct TableColumn {
  float weight = 1.0F;  ///< Its share of a width that gives every column its least.
  float least = 0.0F;   ///< Narrower than this, its text would break where it must not.
  float wish = 0.0F;    ///< What it takes for its text to wrap no more than it has to.
};

enum class TableFit : std::uint8_t {
  kWeights,  ///< The columns share the room by their weights.
  kContent,  ///< Each column gets its least, and the rest goes to those that wish for more.
  kScroll,   ///< Each column gets its wish: the table is wider than the room and scrolls.
};

/// How the columns of a table share `room` pixels of content.
struct ColumnPlan {
  TableFit fit = TableFit::kWeights;
  /// One per column: their weights, or their widths when the content decides.
  std::vector<float> widths{};
};

/// Plans `columns` into `room`: by their weights when that gives each its least; otherwise by
/// their content, when their leasts fit; otherwise wider than the room.
[[nodiscard]] ColumnPlan PlanColumns(std::span<const TableColumn> columns, float room);

/// A table `width` pixels wide, its columns planned by PlanColumns. One that does not fit sits
/// in a box `width` wide that scrolls sideways, so that only the table moves (with a finger
/// too), and the text around it keeps its width.
/// Converts to true while the table is open, as BeginTable; the destructor ends what it began.
class WideTable {
 public:
  WideTable(const char* id, std::span<const TableColumn> columns, ImGuiTableFlags flags,
            float width);
  ~WideTable();
  WideTable(const WideTable&) = delete;
  WideTable& operator=(const WideTable&) = delete;
  WideTable(WideTable&&) = delete;
  WideTable& operator=(WideTable&&) = delete;

  explicit operator bool() const noexcept { return open_; }
  /// It did not fit: it scrolls sideways.
  [[nodiscard]] bool Scrolls() const noexcept { return scrolls_; }

 private:
  bool scrolls_ = false;
  bool open_ = false;
};

}  // namespace dsb::app_ui
