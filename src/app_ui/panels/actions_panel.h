#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

#include "dsb/assets/icons_lucide.h"
#include "dsb/harness/action_log.h"
#include "dsb/harness/story_session.h"

#include "panel.h"

namespace dsb::app_ui {

/// The Actions panel: what the live story reported with Ctx::Action, newest first. A row shows
/// when it happened (story time), the action's name, its payload cut to one line (a tooltip
/// holds all of it) and, for a run of identical actions, how many there were.
///
/// "Clear" empties the list without touching the story: the action log belongs to the session
/// and the panel only reads it, so the panel remembers how many actions had been reported when
/// it was cleared and lists the ones after. Another session, or a restarted one, starts over.
class ActionsPanel final : public Panel {
 public:
  [[nodiscard]] std::string_view Id() const override { return "actions"; }
  [[nodiscard]] std::string_view Title() const override { return "Actions"; }
  [[nodiscard]] char32_t Icon() const override { return icons::kZap; }
  void Draw(AppContext& app) override;

  /// The actions of `session` the panel lists: those reported since the last Clear, oldest
  /// first, as the session keeps them.
  [[nodiscard]] std::span<const harness::ActionRecord> Shown(
      const harness::StorySession& session) const;
  /// Hides every action `session` has reported so far, as the panel's "Clear" button does;
  /// for a "Clear actions" command.
  void Clear(const harness::StorySession& session);

 private:
  /// Forgets a Clear that belongs to another session, or to this one before it restarted.
  void Track(const harness::StorySession& session);

  std::uint64_t run_ = 0;    ///< The ActionLog::Run() `cleared_` counts in.
  std::size_t cleared_ = 0;  ///< ActionLog::Total() when the list was last cleared.
};

/// The panel's list of `actions` (oldest first, as the session keeps them): one row per run,
/// newest first, scrolling in the rest of the window. Draws nothing for no actions.
void DrawActionList(const Tokens& tokens, std::span<const harness::ActionRecord> actions);

/// When an action happened, as its row shows it: story seconds with two decimals, "1.25s".
[[nodiscard]] std::string ActionTimeLabel(double seconds);

}  // namespace dsb::app_ui
