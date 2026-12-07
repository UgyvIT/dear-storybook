#include "text_table.h"

#include <algorithm>
#include <cstddef>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "dsb/base/utf8.h"

namespace dsb::cli {
namespace {

constexpr std::string_view kGap = "  ";

void AppendLine(std::string& text, const std::vector<std::string>& cells,
                const std::vector<std::size_t>& widths) {
  std::string line;
  for (std::size_t column = 0; column < cells.size(); ++column) {
    line += cells[column];
    if (column + 1 < cells.size()) {
      line.append(widths[column] - utf8::CountCodePoints(cells[column]), ' ');
      line += kGap;
    }
  }
  while (line.ends_with(' ')) {
    line.pop_back();
  }
  text += line + '\n';
}

}  // namespace

TextTable::TextTable(std::vector<std::string> header) : header_(std::move(header)) {}

void TextTable::AddRow(std::vector<std::string> cells) {
  cells.resize(header_.size());
  rows_.push_back(std::move(cells));
}

std::string TextTable::Render() const {
  std::vector<std::size_t> widths(header_.size());
  for (std::size_t column = 0; column < header_.size(); ++column) {
    widths[column] = utf8::CountCodePoints(header_[column]);
    for (const std::vector<std::string>& row : rows_) {
      widths[column] = std::max(widths[column], utf8::CountCodePoints(row[column]));
    }
  }
  std::string text;
  AppendLine(text, header_, widths);
  for (const std::vector<std::string>& row : rows_) {
    AppendLine(text, row, widths);
  }
  return text;
}

}  // namespace dsb::cli
