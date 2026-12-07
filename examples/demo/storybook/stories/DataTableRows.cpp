#include "DataTableRows.h"

#include <array>
#include <cstddef>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace demo::storybook {
namespace {

constexpr int kRowCount = 10;
constexpr std::size_t kCellsPerRow = 4;
// The cells of a row without its plan: name, status and revenue.
constexpr std::array<std::size_t, 3> kWithoutPlan{0, 2, 3};

constexpr std::array<std::string_view, 12> kNames{
    "Northwind", "Contoso", "Fabrikam",  "Tailspin",    "Wingtip", "Litware",
    "Proseware", "Alpine",  "Woodgrove", "Blue Yonder", "Lucerne", "Humongous"};
constexpr std::array<std::string_view, 8> kSuffixes{"Traders", "Labs",  "Toys",      "Systems",
                                                    "Studio",  "Works", "Logistics", "Foods"};
// More active customers than any other status, as in a healthy business.
constexpr std::array<std::string_view, 6> kStatuses{"Active", "Active",   "Active",
                                                    "Trial",  "Past due", "Cancelled"};

// A plan and the range of its monthly revenue, in dollars.
struct Plan {
  std::string_view name;
  long long low = 0;
  long long high = 0;
};
constexpr std::array<Plan, 5> kPlans{{{.name = "Free", .low = 0, .high = 0},
                                      {.name = "Starter", .low = 29, .high = 99},
                                      {.name = "Team", .low = 199, .high = 599},
                                      {.name = "Business", .low = 900, .high = 2400},
                                      {.name = "Enterprise", .low = 4000, .high = 12000}}};

template <class T, std::size_t N>
const T& Pick(dsb::Random& rng, const std::array<T, N>& items) {
  return rng.Pick(std::span<const T>(items));
}

// "$12,400": dollars with thousands separators.
std::string Dollars(long long amount) {
  std::string digits = std::to_string(amount);
  constexpr std::ptrdiff_t kGroup = 3;
  for (auto i = static_cast<std::ptrdiff_t>(digits.size()) - kGroup; i > 0; i -= kGroup) {
    digits.insert(static_cast<std::size_t>(i), 1, ',');
  }
  return "$" + digits;
}

// The rows and the text their views point into, which must not move once built.
struct Storage {
  std::vector<std::string> text;
  std::vector<std::string_view> cells;
  std::vector<ui::DataRow> rows;
  std::vector<std::string_view> cellsWithoutPlan;
  std::vector<ui::DataRow> rowsWithoutPlan;
};

// The rows over `cells`, `per_row` cells each.
std::vector<ui::DataRow> RowsOver(std::span<const std::string_view> cells, std::size_t per_row) {
  std::vector<ui::DataRow> rows;
  for (std::size_t first = 0; first + per_row <= cells.size(); first += per_row) {
    rows.push_back({.cells = cells.subspan(first, per_row)});
  }
  return rows;
}

Storage Generate(dsb::Random& rng) {
  Storage storage;
  storage.text.reserve(kRowCount * kCellsPerRow);
  for (int row = 0; row < kRowCount; ++row) {
    const Plan& plan = Pick(rng, kPlans);
    storage.text.push_back(std::format("{} {}", Pick(rng, kNames), Pick(rng, kSuffixes)));
    storage.text.emplace_back(plan.name);
    storage.text.emplace_back(Pick(rng, kStatuses));
    storage.text.push_back(Dollars(rng.NextInt(plan.low, plan.high)));
  }
  storage.cells.assign(storage.text.begin(), storage.text.end());
  for (std::size_t row = 0; row < kRowCount; ++row) {
    for (const std::size_t cell : kWithoutPlan) {
      storage.cellsWithoutPlan.push_back(storage.cells[(row * kCellsPerRow) + cell]);
    }
  }
  storage.rows = RowsOver(storage.cells, kCellsPerRow);
  storage.rowsWithoutPlan = RowsOver(storage.cellsWithoutPlan, kWithoutPlan.size());
  return storage;
}

const Storage& StorageFrom(dsb::Random& rng) {
  static const Storage kStorage = Generate(rng);
  return kStorage;
}

}  // namespace

std::span<const ui::DataRow> CustomerRows(dsb::Random& rng) {
  return StorageFrom(rng).rows;
}

std::span<const ui::DataRow> CustomerRowsWithoutPlan(dsb::Random& rng) {
  return StorageFrom(rng).rowsWithoutPlan;
}

}  // namespace demo::storybook
