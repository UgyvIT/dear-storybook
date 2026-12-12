#pragma once

#include <memory>
#include <string>
#include <string_view>

#include "dsb/core/registry.h"
#include "dsb/harness/session_config.h"
#include "dsb/harness/story_session.h"

namespace dsb::testing {

/// A private registry with the stories the harness tests draw. Their props are
/// {"text": "Hello", "lines": 1}.
///
/// - test-label--default: `lines` lines of `text`.
/// - test-label--button: a button labelled `text`; reports "clicked".
/// - test-label--reporter: logs "rendered" and reports a "rendered" action with the text,
///   every frame.
/// - test-label--counter: counts its frames in ImGui's state storage and reports the count as
///   a "count" action.
/// - test-label--asserting: fails an IM_ASSERT when `lines` exceeds 9.
/// - test-label--unknown-texture: an image of a texture never registered with ImGui.
/// - test-label--card-list: a list 150 px tall of `lines` cards 60 px tall, the third cut off.
/// - test-label--throwing: throws std::runtime_error("bad text") when `text` is "throw".
/// - test-label--unbalanced: leaves an ID pushed.
/// - test-label--tooltip: opens a tooltip at canvas position (300, 200).
/// - test-label--hovered: a button with hover forced by the story. Reports the resolved flags.
/// - test-label--marked: a "First" button marked as the target, then a button labelled `text`.
/// - test-label--hint: a button labelled `text` with a tooltip.
/// - test-label--modifiers: takes on ImGui's Mac behaviour when `text` is "mac", and reports the
///   Ctrl and Super keys it sees held as a "held" action, such as "Ctrl LeftCtrl RightCtrl ".
/// - test-label--press-timer: a button labelled `text`; reports how long it has been held down,
///   rounded to whole seconds, as a "held" action: "-1" while it is not.
/// - test-label--fade-in: the text, timed from its first frame on ImGui's clock; reports the
///   seconds since then, rounded to whole ones, as a "shown" action.
/// - test-label--forced: reports the forced states it sees as a "forced" action.
/// - test-label--callback: the text, then a custom draw callback.
/// - test-card--default: the text in a component decorated with a 240 px container and the
///   "sunken" background.
class TestStories {
 public:
  TestStories();

  /// The story with `id`; throws std::out_of_range if there is none.
  [[nodiscard]] const StoryEntry& Story(std::string_view id) const;
  /// A session of the story; throws std::runtime_error with the error message on failure.
  [[nodiscard]] std::unique_ptr<harness::StorySession> Session(
      std::string_view id, const harness::SessionConfig& config = {}) const;

 private:
  Registry registry_;
};

/// The payload of the last action that the story of `session` reported, or "<no action>" without
/// one: a test that expects a payload then fails, where back() on the empty log is undefined.
[[nodiscard]] std::string LastActionPayload(const harness::StorySession& session);

}  // namespace dsb::testing
