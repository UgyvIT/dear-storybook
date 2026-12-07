#include "CalendarDates.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <string_view>

namespace demo::ui::detail {
namespace {

namespace chrono = std::chrono;

constexpr int kMonths = 12;
constexpr int kLastYear = 9999;

constexpr std::array<std::string_view, kMonths> kMonthNames{
    "January", "February", "March",     "April",   "May",      "June",
    "July",    "August",   "September", "October", "November", "December"};

// Sunday first, as std::chrono::weekday::c_encoding counts.
constexpr std::array<std::string_view, kWeekDays> kWeekdayNames{"Su", "Mo", "Tu", "We",
                                                                "Th", "Fr", "Sa"};

chrono::year_month_day ToChrono(const Date& date) {
  return {chrono::year{date.year}, chrono::month{static_cast<unsigned>(date.month)},
          chrono::day{static_cast<unsigned>(date.day)}};
}

Date FromChrono(const chrono::year_month_day& date) {
  return {.year = static_cast<int>(date.year()),
          .month = static_cast<int>(static_cast<unsigned>(date.month())),
          .day = static_cast<int>(static_cast<unsigned>(date.day()))};
}

// The column of the grid in which `day` falls.
int Column(chrono::weekday day, WeekStart start) {
  const auto sunday_based = static_cast<int>(day.c_encoding());
  return start == WeekStart::Sunday ? sunday_based : (sunday_based + kWeekDays - 1) % kWeekDays;
}

}  // namespace

YearMonth Clamped(YearMonth shown) {
  return {.year = std::clamp(shown.year, 1, kLastYear),
          .month = std::clamp(shown.month, 1, kMonths)};
}

YearMonth Step(YearMonth shown, int months) {
  // Months counted from January of year 0, kept within January 1 to December 9999 as a whole:
  // clamping the year and the month apart would turn January 1 back into December 1.
  const YearMonth from = Clamped(shown);
  const int index = std::clamp((from.year * kMonths) + (from.month - 1) + months, kMonths,
                               (kLastYear * kMonths) + kMonths - 1);
  return {.year = index / kMonths, .month = (index % kMonths) + 1};
}

int DaysIn(YearMonth month) {
  const chrono::year_month_day_last last{
      chrono::year{month.year},
      chrono::month_day_last{chrono::month{static_cast<unsigned>(month.month)}}};
  return static_cast<int>(static_cast<unsigned>(last.day()));
}

bool IsValid(const Date& date) {
  return date.year >= 1 && date.year <= kLastYear && date.month >= 1 && date.month <= kMonths
         && date.day >= 1 && ToChrono(date).ok();
}

Date GridDay(YearMonth shown, WeekStart start, int cell) {
  const chrono::sys_days first{chrono::year{shown.year}
                               / chrono::month{static_cast<unsigned>(shown.month)} / 1};
  const int lead = Column(chrono::weekday{first}, start);
  return FromChrono(chrono::year_month_day{first + chrono::days{cell - lead}});
}

bool IsWeekend(const Date& date) {
  const chrono::weekday day{chrono::sys_days{ToChrono(date)}};
  return day == chrono::Saturday || day == chrono::Sunday;
}

int IsoWeek(const Date& date) {
  const chrono::sys_days day{ToChrono(date)};
  // The Thursday of the same Monday-to-Sunday week decides the week's year.
  const auto from_monday = static_cast<int>(chrono::weekday{day}.iso_encoding()) - 1;
  const chrono::sys_days thursday = day + chrono::days{3 - from_monday};
  const chrono::year year = chrono::year_month_day{thursday}.year();
  const chrono::sys_days january_first{year / chrono::January / 1};
  return static_cast<int>((thursday - january_first).count() / kWeekDays) + 1;
}

std::string_view MonthName(int month) {
  return kMonthNames[static_cast<std::size_t>(std::clamp(month, 1, kMonths) - 1)];
}

std::string_view WeekdayName(WeekStart start, int column) {
  const int offset = start == WeekStart::Sunday ? 0 : 1;
  return kWeekdayNames[static_cast<std::size_t>((column + offset) % kWeekDays)];
}

}  // namespace demo::ui::detail
