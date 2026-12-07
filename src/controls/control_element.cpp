#include "control_element.h"

#include <cstddef>
#include <cstring>
#include <utility>

#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/controls/touch_claim.h"

#include "control_icons.h"
#include "structural_edit.h"

namespace dsb::controls {
namespace {

constexpr const char* kPayloadType = "DSB_LIST_ELEMENT";

// What a dragged element carries: its list (by path hash, the same in every ID scope) and
// its index.
struct ElementPayload {
  ImGuiID list = 0;
  std::size_t index = 0;
};

// Ctrl plus an arrow key. ImGui chords are plain ints, hence the casts.
constexpr ImGuiKeyChord CtrlChord(ImGuiKey key) {
  return static_cast<ImGuiKeyChord>(static_cast<unsigned>(ImGuiMod_Ctrl)
                                    | static_cast<unsigned>(key));
}

ImGuiID ListId(const ElementSlot& slot) {
  return ImHashStr(slot.list->path.c_str());
}

// Where the keyboard last moved an element of the list, for the handle there to take the focus:
// the index plus one, in the window's storage; 0 for none.
ImGuiID MovedToKey(const ElementSlot& slot) {
  return ImHashStr("##moved-to", 0, ListId(slot));
}

void Move(const ElementSlot& slot, const DrawContext& ctx, std::size_t to) {
  ctx.Edit(WithElementMoved(*ctx.tree, *slot.list, slot.index, to));
  // A handle's ID comes from its index, so the focus would stay with the element moved into
  // this place; arrow navigation reaches the next handle only when no members lie between.
  ImGui::GetStateStorage()->SetInt(MovedToKey(slot), static_cast<int>(to) + 1);
}

// Gives the focus to the handle just drawn when the keyboard moved its element here.
void TakeFocusOfAMovedElement(const ElementSlot& slot) {
  ImGuiStorage* storage = ImGui::GetStateStorage();
  if (storage->GetInt(MovedToKey(slot)) == static_cast<int>(slot.index) + 1) {
    storage->SetInt(MovedToKey(slot), 0);
    ImGui::FocusItem();
  }
}

void HandleKeys(const ElementSlot& slot, const DrawContext& ctx) {
  if (!ImGui::IsItemFocused()) {
    return;
  }
  const std::size_t count = slot.list->children.size();
  if (slot.index > 0 && ImGui::IsKeyChordPressed(CtrlChord(ImGuiKey_UpArrow))) {
    Move(slot, ctx, slot.index - 1);
  } else if (slot.index + 1 < count && ImGui::IsKeyChordPressed(CtrlChord(ImGuiKey_DownArrow))) {
    Move(slot, ctx, slot.index + 1);
  }
}

}  // namespace

void DrawHandle(const ElementSlot& slot, const DrawContext& ctx) {
  const ImVec2 size(kHandleWidth, ImGui::GetFrameHeight());
  ImGui::InvisibleButton("##handle", size, ImGuiButtonFlags_EnableNav);
  TakeFocusOfAMovedElement(slot);
  ClaimTouchDrag();  // a finger on the handle reorders, it does not scroll
  const ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
  const bool lit = ImGui::IsItemHovered() || ImGui::IsItemActive();
  DrawIcon(*ImGui::GetWindowDrawList(), Icon::kGrip, rect.GetCenter(), size.y,
           ImGui::GetColorU32(lit ? ImGuiCol_Text : ImGuiCol_TextDisabled));
  ImGui::RenderNavCursor(rect, ImGui::GetItemID());
  // ImGui's Mac behaviour has Cmd press the Ctrl chords that HandleKeys listens for.
  const char* ctrl = ImGui::GetIO().ConfigMacOSXBehaviors ? "Cmd" : "Ctrl";
  ImGui::SetItemTooltip("Drag to reorder, or %s+Up / %s+Down", ctrl, ctrl);
  if (ImGui::BeginDragDropSource()) {
    const ElementPayload payload{.list = ListId(slot), .index = slot.index};
    ImGui::SetDragDropPayload(kPayloadType, &payload, sizeof(payload));
    ImGui::Text("Move item %zu", slot.index);
    ImGui::EndDragDropSource();
  }
  AcceptElementDrop(slot, ctx);
  HandleKeys(slot, ctx);
}

void AcceptElementDrop(const ElementSlot& slot, const DrawContext& ctx) {
  if (!ImGui::BeginDragDropTarget()) {
    return;
  }
  if (const ImGuiPayload* dropped = ImGui::AcceptDragDropPayload(kPayloadType);
      dropped != nullptr && std::cmp_equal(dropped->DataSize, sizeof(ElementPayload))) {
    ElementPayload payload;
    std::memcpy(&payload, dropped->Data, sizeof(payload));
    if (payload.list == ListId(slot) && payload.index != slot.index) {
      ctx.Edit(WithElementMoved(*ctx.tree, *slot.list, payload.index, slot.index));
    }
  }
  ImGui::EndDragDropTarget();
}

void DrawRemoveButton(const ElementSlot& slot, const DrawContext& ctx) {
  if (IconButton("##remove", Icon::kRemove, "Remove")) {
    ctx.Edit(WithElementRemoved(*ctx.tree, *slot.list, slot.index));
  }
}

}  // namespace dsb::controls
