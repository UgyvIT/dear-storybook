#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace dsb::cli {

/// Rows of text printed as left-aligned columns separated by two spaces, the way terminal
/// tools list things. Widths count code points, so accented names line up.
class TextTable {
 public:
  explicit TextTable(std::vector<std::string> header);

  /// Missing cells are empty; extra cells are dropped.
  void AddRow(std::vector<std::string> cells);

  [[nodiscard]] std::size_t RowCount() const noexcept { return rows_.size(); }

  /// The header and the rows, each line without trailing spaces and ending in a newline.
  [[nodiscard]] std::string Render() const;

 private:
  std::vector<std::string> header_;
  std::vector<std::vector<std::string>> rows_;
};

}  // namespace dsb::cli
