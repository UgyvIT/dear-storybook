#include "CalendarNav.h"

#include <algorithm>
#include <format>
#include <string>

#include <imgui.h>

namespace demo::ui::detail {
namespace {

YearMonth MonthOf(const Date& date) {
  return {.year = date.year, .month = date.month};
}

// A date as one number, for Dear ImGui's state storage; 0 is no date.
int Encoded(const Date& date) {
  return (date.year * 10000) + (date.month * 100) + date.day;
}

ImGuiKeyChord Shifted(ImGuiKey key) {
  return static_cast<ImGuiKeyChord>(static_cast<unsigned>(ImGuiMod_Shift)
                                    | static_cast<unsigned>(key));
}

ImGuiID FocusRequestId() {
  return ImGui::GetID("##focus-request");
}

}  // namespace

std::string LongDate(const Date& date) {
  return std::format("{} {} {}", date.day, MonthName(date.month), date.year);
}

std::string Unavailable(const Date& day, const CalendarProps& props) {
  if (!IsValid(day)) {
    return "Outside the calendar";
  }
  if (IsValid(props.earliest) && day < props.earliest) {
    return std::format("Available from {}", LongDate(props.earliest));
  }
  if (IsValid(props.latest) && props.latest < day) {
    return std::format("Available until {}", LongDate(props.latest));
  }
  if (props.disableWeekends && IsWeekend(day)) {
    return "Weekends are not available";
  }
  return {};
}

Date NearestAvailable(const Date& day, const CalendarProps& props) {
  const int last = DaysIn(MonthOf(day));
  for (int distance = 0; distance < last; ++distance) {
    for (const int candidate : {day.day - distance, day.day + distance}) {
      const Date date{.year = day.year, .month = day.month, .day = candidate};
      if (candidate >= 1 && candidate <= last && Unavailable(date, props).empty()) {
        return date;
      }
    }
  }
  return day;
}

namespace {

// Whether any day of `month` can be picked under the limits of `props`.
bool HasDayToPick(YearMonth month, const CalendarProps& props) {
  const Date first{.year = month.year, .month = month.month, .day = 1};
  return Unavailable(NearestAvailable(first, props), props).empty();
}

}  // namespace

YearMonth Reachable(YearMonth shown, int months, const CalendarProps& props) {
  YearMonth target = Step(shown, months);
  if (IsValid(props.earliest)) {
    target = std::max(target, MonthOf(props.earliest));
  }
  if (IsValid(props.latest)) {
    target = std::min(target, MonthOf(props.latest));
  }
  // The month of a limit may hold no day to pick: from a Saturday the 30th on, without
  // weekends. Back towards `shown` then, which stops it.
  const int back = shown < target ? -1 : 1;
  while (target != shown && !HasDayToPick(target, props)) {
    target = Step(target, back);
  }
  const bool moves = months < 0 ? target < shown : (months > 0 && shown < target);
  return moves ? target : shown;
}

int PagedMonths() {
  // Every chord is submitted every frame, so that each keeps its route.
  const ImGuiInputFlags repeat = ImGuiInputFlags_Repeat;
  const bool year_back = ImGui::Shortcut(Shifted(ImGuiKey_PageUp), repeat);
  const bool year_forward = ImGui::Shortcut(Shifted(ImGuiKey_PageDown), repeat);
  const bool back = ImGui::Shortcut(ImGuiKey_PageUp, repeat);
  const bool forward = ImGui::Shortcut(ImGuiKey_PageDown, repeat);
  constexpr int kYear = 12;
  return (year_forward ? kYear : 0) - (year_back ? kYear : 0) + (forward ? 1 : 0) - (back ? 1 : 0);
}

void RequestFocus(const Date& date) {
  ImGui::GetStateStorage()->SetInt(FocusRequestId(), Encoded(date));
}

bool TakeFocus(const Date& date) {
  ImGuiStorage& storage = *ImGui::GetStateStorage();
  const ImGuiID id = FocusRequestId();
  if (storage.GetInt(id, 0) != Encoded(date)) {
    return false;
  }
  storage.SetInt(id, 0);
  return true;
}

void ForgetFocusRequest() {
  ImGui::GetStateStorage()->SetInt(FocusRequestId(), 0);
}

}  // namespace demo::ui::detail
