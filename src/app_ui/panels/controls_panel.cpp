#include "panels/controls_panel.h"

#include <string_view>

#include <imgui.h>
#include <imgui_internal.h>

#include "dsb/assets/icons_lucide.h"
#include "dsb/base/expected.h"
#include "dsb/base/log.h"
#include "dsb/controls/controls.h"
#include "dsb/describe/json_codec.h"

#include "panels/no_session.h"
#include "widgets/button.h"
#include "widgets/empty_state.h"
#include "widgets/text.h"

namespace dsb::app_ui {
namespace {

// The props editor; applies resets and structural edits, which DrawControls leaves to its caller
// because they invalidate the trees it is drawing from.
void DrawEditor(StoryHost& story) {
  ArgsInstance& args = story.Session()->Args();
  const describe::FieldTree current = args.Reflect();
  const describe::FieldTree initial = args.ReflectInitial();
  const controls::ControlsResult result = controls::DrawControls(current, initial, args.Buffers());
  if (result.reset_all) {
    story.ResetArgs();
  } else if (result.structural_edit) {
    args.Reset();
    if (const Expected<void> applied =
            story.Session()->ApplyArgsJson(*result.structural_edit, describe::ReadOnly::kSet);
        !applied) {
      LogWarn("controls", "The edit could not be applied: {}", applied.error().ToString());
    }
  }
}

// Takes the keyboard from the field of this window, or of a popup it opened (a colour
// picker's), that has it, if one does, and drops its text: a text field let go of writes what
// it was editing, a frame later, to the field that then has its id.
void ReleaseActiveField() {
  ImGuiContext& g = *ImGui::GetCurrentContext();
  if (g.ActiveIdWindow == nullptr
      || !ImGui::IsWindowChildOf(g.ActiveIdWindow, ImGui::GetCurrentWindow(), true, false)) {
    return;
  }
  const ImGuiID field = g.ActiveId;
  ImGui::ClearActiveID();
  if (g.InputTextDeactivatedState.ID == field) {
    g.InputTextDeactivatedState.ID = 0;
  }
}

}  // namespace

void ControlsPanel::Draw(AppContext& app) {
  const Tokens& tokens = *app.tokens;
  StoryHost& story = *app.story;
  // A field that has the keyboard edits its own copy of the text. When the args were replaced
  // meanwhile (another story opened, Reset all props: both have shortcuts that work while
  // typing), its next key would write the old text over the new args.
  if (story.ArgsGeneration() != args_generation_) {
    args_generation_ = story.ArgsGeneration();
    ReleaseActiveField();
  }
  harness::StorySession* session = story.Session();
  if (session == nullptr) {
    DrawNoSession(app, icons::kSlidersHorizontal, "edit its props");
    return;
  }
  if (session->Args().Reflect().fields.empty()) {
    static_cast<void>(EmptyState(tokens, {.icon = icons::kSlidersHorizontal,
                                          .title = "No props",
                                          .body = "This component has no props."}));
    return;
  }
  DrawEditor(story);
  ImGui::SameLine();  // beside the "Reset all" that DrawControls ends with
  if (Button(tokens, "Save as story", ButtonKind::kPrimary)) {
    ArgsInstance& args = session->Args();
    save_dialog_.Open(story.Params().story,
                      describe::ToJsonDiff(args.Reflect(), args.ReflectInitial()));
  }
  if (const std::string_view saved = save_dialog_.LastSaved(story.Params().story); !saved.empty()) {
    WrappedText(tokens, saved, TextTone::kSuccess);
  }
}

void ControlsPanel::DrawDialog(const AppContext& app) {
  save_dialog_.Draw(*app.tokens, *app.service);
}

}  // namespace dsb::app_ui
