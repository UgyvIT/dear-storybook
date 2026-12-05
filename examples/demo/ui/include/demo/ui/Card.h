#pragma once

#include <optional>
#include <string_view>

namespace demo::ui {

/// The buttons at the bottom of a Card.
struct CardFooter {
  std::string_view primaryLabel = "Open report";
  std::string_view secondaryLabel = "Share";  ///< Empty draws only the primary button.
};

template <class V>
void Describe(CardFooter& f, V& v) {
  v.field("primaryLabel", f.primaryLabel).doc("The card's main action, as a verb.");
  v.field("secondaryLabel", f.secondaryLabel).doc("A second action; empty draws none.");
}

struct CardProps {
  std::string_view title = "Quarterly report";
  std::string_view subtitle = "Updated 2 hours ago";
  std::string_view body =
      "Revenue grew 12 % on the previous quarter, led by the new subscription plans.";
  bool elevated = false;  ///< Lifts the card off the surface with a shadow.
  float width = 320.0F;   ///< In logical pixels; 0 fills the available width.
  std::optional<CardFooter> footer{};
};

struct CardResult {
  bool primaryClicked = false;
  bool secondaryClicked = false;
};

/// A bordered container for one subject: a title, a subtitle and a body that wraps, and an
/// optional footer with up to two buttons at its right end. Elevated cards sit on a raised
/// fill with a shadow. `id` is the Dear ImGui id, unique in the window ("##report").
CardResult Card(const char* id, const CardProps& props = {});

template <class V>
void Describe(CardProps& p, V& v) {
  v.field("title", p.title);
  v.field("subtitle", p.subtitle).doc("A line of context under the title; empty draws none.");
  v.field("body", p.body).multiline().doc("Wraps to the card's width.");
  v.field("elevated", p.elevated).doc("A raised fill and a shadow: for cards that float.");
  v.field("width", p.width).range(0, 800).unit("px").doc("0 fills the available width.");
  v.field("footer", p.footer).doc("Buttons along the bottom.");
}

}  // namespace demo::ui
