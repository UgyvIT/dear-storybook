#pragma once

#include <string_view>

#include "demo/ui/Tone.h"

namespace demo::ui {

struct AlertProps {
  std::string_view title = "Update available";
  std::string_view message = "Version 2.4 fixes the sync problems some of you reported.";
  Tone tone = Tone::Info;
  bool dismissible = false;        ///< Adds a close button at the top right.
  std::string_view actionLabel{};  ///< Adds a small button under the message; empty adds none.
};

struct AlertResult {
  bool dismissed = false;  ///< The close button was clicked: stop drawing the alert.
  bool actionClicked = false;
};

/// A message that stays in the layout until it is resolved or dismissed, in a box tinted with
/// its tone, with the tone's icon, a title and a message that wraps. It fills the available
/// width. `id` is the Dear ImGui id, unique in the window ("##update").
AlertResult Alert(const char* id, const AlertProps& props = {});

template <class V>
void Describe(AlertProps& p, V& v) {
  v.field("title", p.title).doc("The gist in a few words.");
  v.field("message", p.message).multiline().doc("Details and what to do next; wraps.");
  v.field("tone", p.tone).doc("Its colour and icon; the title must say the same in words.");
  v.field("dismissible", p.dismissible).doc("Adds a close button; the caller hides the alert.");
  v.field("actionLabel", p.actionLabel).doc("Adds a button under the message.");
}

}  // namespace demo::ui
