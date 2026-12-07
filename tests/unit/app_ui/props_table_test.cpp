#include "panels/props_table.h"

#include <algorithm>
#include <array>
#include <string_view>
#include <utility>
#include <vector>

#include <gtest/gtest.h>
#include <imgui.h>
#include <imgui_internal.h>

#include "panels/props_rows.h"
#include "theme/tokens.h"
#include "ui_harness.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

using testing::UiHarness;

constexpr std::array<std::string_view, 5> kCaptions{"Name", "Type", "Default", "Constraints",
                                                    "Description"};

// The table drawn in this frame.
const ImGuiTable* DrawnTable() {
  ImGuiContext& context = *ImGui::GetCurrentContext();
  for (int i = 0; i < context.Tables.GetMapSize(); ++i) {
    const ImGuiTable* table = context.Tables.TryGetMapData(i);
    if (table != nullptr && table->LastFrameActive == context.FrameCount) {
      return table;
    }
  }
  return nullptr;
}

// How much room the tightest caption has left in its column, in the table drawn in this frame:
// negative when one is wider than its column, and wraps.
float CaptionRoom(const Tokens& tokens) {
  const ImGuiTable* table = DrawnTable();
  if (table == nullptr || std::cmp_not_equal(table->ColumnsCount, kCaptions.size())) {
    ADD_FAILURE() << "no props table was drawn";
    return 0.0F;
  }
  const FontScope font(tokens.fonts.semibold, prose_size::kSmall);
  float room = 0.0F;
  for (int i = 0; i < table->ColumnsCount; ++i) {
    const ImGuiTableColumn& column = table->Columns[i];
    const std::string_view caption = kCaptions.at(static_cast<std::size_t>(i));
    const float needed = ImGui::CalcTextSize(caption.data(), caption.data() + caption.size()).x;
    room = i == 0 ? column.WorkMaxX - column.WorkMinX - needed
                  : std::min(room, column.WorkMaxX - column.WorkMinX - needed);
  }
  return room;
}

// With cells narrower than the captions, the captions alone size the columns. A column exactly
// as wide as its caption lost a pixel to the table's rounding, and the caption broke inside the
// word: "Nam" over "e" at 125%.
TEST(PropsTable, KeepsEveryCaptionOnOneLine) {
  const std::vector<PropRow> rows = {{.name = "x", .type = "int", .default_value = "0"}};
  for (const float scale : {1.0F, 1.25F, 1.5F}) {
    UiHarness ui(ChromeTheme::kDark, 1000, 200, scale);
    // Narrow enough to scroll, through the columns' own widths, to wide enough for the weights.
    for (int half_pixels = 300; half_pixels <= 1400; ++half_pixels) {
      const float width = static_cast<float>(half_pixels) * 0.5F;
      float room = 0.0F;
      ui.Frames(
          [&] {
            PropsTable(ui.Get(), rows, width);
            room = CaptionRoom(ui.Get());
          },
          2);
      ASSERT_GE(room, 0.0F) << "at " << width << " px, scale " << scale;
    }
  }
}

}  // namespace
}  // namespace dsb::app_ui
