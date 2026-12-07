#include "control_enum.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <variant>

#include <imgui.h>

#include "dsb/describe/enum_traits.h"

#include "control_row.h"

namespace dsb::controls {
namespace {

using describe::EnumInfo;

constexpr float kSegmentGap = 1.0F;

std::string NameOf(const EnumInfo& info, std::int64_t value) {
  const describe::EnumEntry* entry = info.FindByValue(value);
  return entry != nullptr ? std::string(entry->name) : std::format("{} (unnamed)", value);
}

// Whether every enumerator fits a segment of an equal share of the width.
bool FitsSegments(const EnumInfo& info, float width) {
  const auto count = static_cast<int>(info.entries.size());
  if (count == 0 || count > kMaxSegments) {
    return false;
  }
  const float segment =
      (width - (kSegmentGap * static_cast<float>(count - 1))) / static_cast<float>(count);
  const float padding = ImGui::GetStyle().FramePadding.x * 2.0F;
  return std::ranges::all_of(info.entries, [&](const describe::EnumEntry& entry) {
    const std::string name(entry.name);
    return ImGui::CalcTextSize(name.c_str()).x + padding <= segment;
  });
}

std::optional<std::int64_t> Segments(const EnumInfo& info, std::int64_t current, float width) {
  const auto count = static_cast<float>(info.entries.size());
  const float segment = (width - (kSegmentGap * (count - 1.0F))) / count;
  std::optional<std::int64_t> chosen;
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                      ImVec2(kSegmentGap, ImGui::GetStyle().ItemSpacing.y));
  for (std::size_t i = 0; i < info.entries.size(); ++i) {
    const describe::EnumEntry& entry = info.entries[i];
    const bool selected = entry.value == current;
    if (i > 0) {
      ImGui::SameLine();
    }
    ImGui::PushID(static_cast<int>(i));
    if (selected) {
      ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
      ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
                            ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
    }
    const std::string name(entry.name);
    if (ImGui::Button(name.c_str(), ImVec2(segment, 0.0F))) {
      chosen = entry.value;
    }
    if (selected) {
      ImGui::PopStyleColor(2);
    }
    ImGui::PopID();
  }
  ImGui::PopStyleVar();
  return chosen;
}

std::optional<std::int64_t> Combo(const EnumInfo& info, std::int64_t current) {
  std::optional<std::int64_t> chosen;
  if (!ImGui::BeginCombo(kValueId, NameOf(info, current).c_str())) {
    return chosen;
  }
  for (const describe::EnumEntry& entry : info.entries) {
    const bool selected = entry.value == current;
    const std::string name(entry.name);
    if (ImGui::Selectable(name.c_str(), selected)) {
      chosen = entry.value;
    }
    if (selected) {
      ImGui::SetItemDefaultFocus();
    }
  }
  ImGui::EndCombo();
  return chosen;
}

}  // namespace

bool DrawEnum(const describe::Field& field, describe::ArgBuffers& buffers) {
  if (field.enum_info == nullptr) {
    return false;
  }
  const describe::FieldValue value = field.Get();
  const auto* held = std::get_if<std::int64_t>(&value);
  const std::int64_t current = held != nullptr ? *held : 0;
  const float width = ImGui::CalcItemWidth();
  const std::optional<std::int64_t> chosen = FitsSegments(*field.enum_info, width)
                                                 ? Segments(*field.enum_info, current, width)
                                                 : Combo(*field.enum_info, current);
  if (!chosen || *chosen == current) {
    return false;
  }
  return ApplyValue(field, describe::FieldValue(std::in_place_type<std::int64_t>, *chosen),
                    buffers);
}

}  // namespace dsb::controls
