#pragma once

// Props types written the way a component library writes them (camelCase members, plain enum
// names, a Describe template that does not depend on DearStorybook). Shared by the describe,
// core, harness and controls tests.

#include <string>
#include <string_view>

// NOLINTBEGIN(readability-identifier-naming,misc-non-private-member-variables-in-classes)
namespace sample {

enum class Tone { Neutral, Info, Success, Warning, Danger };

/// Every scalar field kind.
struct BadgeProps {
  std::string_view text = "Received";
  Tone tone = Tone::Info;
  bool filled = true;
  float maxWidth = 0.0F;
  int count = 3;
  unsigned int limit = 10;
  double ratio = 0.5;
  std::string note = "owned";
  const char* tooltip = "Status of the order";
};

template <class V>
void Describe(BadgeProps& p, V& v) {
  v.field("text", p.text).doc("The label; always text, never colour alone.");
  v.field("tone", p.tone).doc("Semantic colour.");
  v.field("filled", p.filled);
  v.field("maxWidth", p.maxWidth).range(0, 400).unit("px").doc("0 = no limit.");
  v.field("count", p.count).range(0, 99);
  v.field("limit", p.limit);
  v.field("ratio", p.ratio).range(0, 1).step(0.05);
  v.field("note", p.note).multiline();
  v.field("tooltip", p.tooltip).options({"Status of the order", "Waiting"});
}

/// An ImVec4 look-alike (RGBA colour) and an ImVec2 look-alike, without depending on ImGui.
struct Color {
  float x = 0.0F;
  float y = 0.0F;
  float z = 0.0F;
  float w = 1.0F;
};
struct Size2 {
  float x = 0.0F;
  float y = 0.0F;
};

/// A nested struct with its own Describe: reflected as a group.
struct CardFooter {
  std::string_view primaryLabel = "Save";
  std::string_view secondaryLabel = "Cancel";
};

template <class V>
void Describe(CardFooter& f, V& v) {
  v.field("primaryLabel", f.primaryLabel).doc("Main action.");
  v.field("secondaryLabel", f.secondaryLabel);
}

/// Colours, 2D vectors and a nested group.
struct CardProps {
  std::string_view title = "Order 1042";
  Color accent{0.42F, 0.55F, 1.0F, 1.0F};
  Size2 padding{12.0F, 8.0F};
  CardFooter footer;
};

template <class V>
void Describe(CardProps& p, V& v) {
  v.field("title", p.title);
  v.field("accent", p.accent).doc("Highlight colour.");
  v.field("padding", p.padding).range(0, 32).unit("px");
  v.field("footer", p.footer).doc("Action buttons.");
}

}  // namespace sample
// NOLINTEND(readability-identifier-naming,misc-non-private-member-variables-in-classes)
