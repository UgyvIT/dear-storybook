#pragma once

#include <string_view>

namespace dsb::services {

// The component contract served as the first part of dsb://conventions. Agents read it before
// writing a component, so it states rules and shows one complete example rather than
// explaining DearStorybook.
inline constexpr std::string_view kComponentContract = R"md(# Component conventions

Every component in this storybook follows one contract. It keeps components testable in
isolation, lets the tools describe them, and keeps call sites short.

## The four parts

1. **Props struct**: an aggregate in which every member has a sensible default. It is cheap
   to copy: `std::string_view` for text, no heavy owned data. Callers use C++20 designated
   initializers and name only what differs from the defaults.
2. **Component function**: immediate mode. The first parameter is a stable ImGui id (tests
   and automation find the component by it), the second is the props.
3. **Result struct**: what happened this frame (clicked, changed, hovered). No callbacks.
4. **Describe function template**: describes the members to a generic visitor. It does not
   depend on DearStorybook, so the component library builds without it.

```cpp
enum class Tone { Neutral, Info, Success, Warning, Danger };

struct StatusBadgeProps {
  std::string_view text = "Received";
  Tone tone = Tone::Info;
  bool filled = true;
  float maxWidth = 0.0f;  // 0: no limit
};

struct StatusBadgeResult {
  bool clicked = false;
  bool hovered = false;
};

StatusBadgeResult StatusBadge(const char* id, const StatusBadgeProps& p = {});

template <class V>
void Describe(StatusBadgeProps& p, V& v) {
  v.field("text", p.text).doc("The label; always text, never colour alone.");
  v.field("tone", p.tone).doc("Semantic colour.");
  v.field("filled", p.filled).doc("Filled label, or a coloured square and text.");
  v.field("maxWidth", p.maxWidth).range(0, 400).unit("px").doc("0 = no limit.");
}
```

A call site names only what differs from the defaults:

```cpp
StatusBadge("##status", {.text = order.StatusText(), .tone = ToneOf(order.status)});
```

## State

| Kind | Example | Rule |
| --- | --- | --- |
| Controlled (the caller holds it) | selected row, field value, open panel | Arrives in the props; changes are reported in the result. A story's render function writes them back to the props, and the controls follow. |
| Internal (ImGui stores it by id) | scroll position, column width, collapsed group | Cleared when the story restarts. |
| Data (from a service) | grid rows, search results | Comes through an interface the caller passes; stories pass generated data. |

A component reads no global state besides the theme and what it is given, so in isolation it
behaves exactly as in the application.

## Describe

`v.field(name, member)` returns a builder whose calls chain: `.doc(text)`, `.label(text)`,
`.range(min, max)`, `.step(step)`, `.unit(unit)`, `.multiline()`, `.options({...})`,
`.readonly()` and `.hidden()`. Use the member's name as the field name, and give every member
whose meaning is not obvious a `.doc()`: it becomes the docs, the JSON Schema description and
the controls' tooltip.

| Member type | Control |
| --- | --- |
| `bool` | checkbox |
| integers, `float`, `double` | drag field; a slider with `.range()`, a unit with `.unit()` |
| `enum class` | picker with the enumerator names |
| `std::string`, `std::string_view`, `const char*` | text field; `.multiline()`, suggestions with `.options()` |
| four floats `x, y, z, w` (`ImVec4` and look-alikes) | colour picker with a hex field |
| two floats `x, y` (`ImVec2` and look-alikes) | two number fields |
| a struct with its own `Describe` | collapsible group |
| `std::vector<T>`, `std::span<const T>` | list editor: add, remove, reorder |
| `std::optional<T>` | "set" checkbox plus the control of `T` |

## Stories

- One `<Component>.stories.cpp` per component, holding a static `dsb::Component<Props>` with
  the title `"Category/Name"`.
- A `Default` story first, then the real use cases. Each story's `.args` changes only what the
  story is about.
- Cover the edges: empty and very long text, every enum value, both ends of every range, and
  the states the component can be in.
- Keep stories deterministic. Do not read clocks, files or global state; take time and
  random numbers from the story context.
- Show interactive states as stories of their own (open, focused, with a selection): play
  scripts can be declared, but no test runs them yet.

## Working with the tools

1. Read this page and the docs of similar components (`list_components`, then
   `dsb://components/{id}`).
2. Write the props, result, `Describe` and the stories, then `reload`.
3. `render_matrix` in dark and light themes and at several scales. Look at the images, fix,
   repeat.
4. `run_tests` with the component's filter: smoke and snapshot tests. Budgets are reported by
   `get_story` but not checked yet.
5. For an intended visual change, inspect it with `diff`, then `accept_baseline` (with
   permission) and include the diff images in the change description.

A component is done when it has a `Describe`, a `Default` story, at least one real use-case
story, a story for each interactive state, green tests and reviewed snapshots.
)md";

}  // namespace dsb::services
