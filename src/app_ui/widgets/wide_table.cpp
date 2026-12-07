#include "widgets/wide_table.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <numeric>
#include <span>
#include <string>
#include <string_view>

#include "imgui_flags.h"
#include "widgets/scopes.h"

namespace dsb::app_ui {
namespace {

template <typename Field>
float Sum(std::span<const TableColumn> columns, Field field) {
  return std::accumulate(
      columns.begin(), columns.end(), 0.0F,
      [field](float sum, const TableColumn& column) { return sum + std::invoke(field, column); });
}

// Every column's share of `room` by its weight is at least its least.
bool WeightsFit(std::span<const TableColumn> columns, float room) {
  const float total = Sum(columns, &TableColumn::weight);
  return total > 0.0F && std::ranges::all_of(columns, [room, total](const TableColumn& column) {
           return room * column.weight / total >= column.least;
         });
}

}  // namespace

TextExtent MeasureWords(ImFont* font, float size, std::string_view text) {
  const FontScope face(font, size);
  const auto measure = [](std::string_view part) {
    return ImGui::CalcTextSize(part.data(), part.data() + part.size()).x;
  };
  TextExtent extent;
  std::size_t line_start = 0;
  std::size_t word_start = 0;
  for (std::size_t i = 0; i <= text.size(); ++i) {
    const bool end = i == text.size();
    if (end || text[i] == ' ' || text[i] == '\n') {
      extent.word = std::max(extent.word, measure(text.substr(word_start, i - word_start)));
      word_start = i + 1;
    }
    if (end || text[i] == '\n') {
      extent.line = std::max(extent.line, measure(text.substr(line_start, i - line_start)));
      line_start = i + 1;
    }
  }
  return extent;
}

ColumnPlan PlanColumns(std::span<const TableColumn> columns, float room) {
  ColumnPlan plan;
  plan.widths.reserve(columns.size());
  if (WeightsFit(columns, room)) {
    plan.fit = TableFit::kWeights;
    std::ranges::transform(columns, std::back_inserter(plan.widths), &TableColumn::weight);
    return plan;
  }
  const auto wish_of = [](const TableColumn& column) {
    return std::max(column.wish, column.least);
  };
  const float leasts = Sum(columns, &TableColumn::least);
  if (leasts > room) {
    plan.fit = TableFit::kScroll;
    std::ranges::transform(columns, std::back_inserter(plan.widths), wish_of);
    return plan;
  }
  // As a browser lays out a table: the room past the leasts goes to the columns in proportion to
  // how much more than their least they wish for, up to their wish.
  plan.fit = TableFit::kContent;
  const float wishes = Sum(columns, wish_of);
  const float share = wishes > leasts ? std::min(1.0F, (room - leasts) / (wishes - leasts)) : 0.0F;
  for (const TableColumn& column : columns) {
    plan.widths.push_back(column.least + ((wish_of(column) - column.least) * share));
  }
  return plan;
}

WideTable::WideTable(const char* id, std::span<const TableColumn> columns, ImGuiTableFlags flags,
                     float width) {
  // With PadOuterX and no vertical borders, each column has the cell padding on both sides.
  const float padding = 2.0F * ImGui::GetStyle().CellPadding.x * static_cast<float>(columns.size());
  const ColumnPlan plan = PlanColumns(columns, width - padding);
  scrolls_ = plan.fit == TableFit::kScroll;
  float table = width;
  if (scrolls_) {
    table = padding + std::accumulate(plan.widths.begin(), plan.widths.end(), 0.0F);
    const std::string box = std::string(id) + "-scroll";
    ImGui::BeginChild(box.c_str(), ImVec2(width, 0.0F), ImGuiChildFlags_AutoResizeY,
                      ImGuiWindowFlags_HorizontalScrollbar);
  }
  // Stretched by their planned widths, the columns get those widths (or their weights' shares)
  // whatever the rounding.
  open_ = ImGui::BeginTable(id, static_cast<int>(columns.size()),
                            CombineFlags(flags, ImGuiTableFlags_SizingStretchProp),
                            ImVec2(table, 0.0F));
  if (open_) {
    for (const float column : plan.widths) {
      ImGui::TableSetupColumn(nullptr, ImGuiTableColumnFlags_WidthStretch, std::max(column, 1.0F));
    }
  }
}

WideTable::~WideTable() {
  if (open_) {
    ImGui::EndTable();
  }
  if (scrolls_) {
    ImGui::EndChild();
  }
}

}  // namespace dsb::app_ui
