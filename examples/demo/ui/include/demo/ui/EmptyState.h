#pragma once

#include <string_view>

namespace demo::ui {

struct EmptyStateProps {
  std::string_view icon{};  ///< One glyph from the host's icon font, in a disc; empty draws none.
  std::string_view title = "No projects yet";
  std::string_view message = "Projects you create or are invited to will appear here.";
  std::string_view actionLabel{};  ///< Adds a primary button; empty adds none.
  bool compact = false;            ///< Smaller and tighter: for panels and table bodies.
};

struct EmptyStateResult {
  bool actionClicked = false;
};

/// What a view shows when it has nothing to show: an optional icon, a title, a message that
/// says why and what to do, and an optional action, centred in the available width. `id` is
/// the Dear ImGui id, unique in the window ("##projects").
EmptyStateResult EmptyState(const char* id, const EmptyStateProps& props = {});

template <class V>
void Describe(EmptyStateProps& p, V& v) {
  v.field("icon", p.icon).doc("One glyph from the host's icon font.");
  v.field("title", p.title).doc("What is missing, in a few words.");
  v.field("message", p.message).multiline().doc("Why it is empty and what to do; wraps.");
  v.field("actionLabel", p.actionLabel).doc("The way out, as a verb: 'Create project'.");
  v.field("compact", p.compact).doc("Smaller and tighter, for panels and table bodies.");
}

}  // namespace demo::ui
