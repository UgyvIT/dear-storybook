# Writing components

A component is ordinary Dear ImGui code in your own library. DearStorybook never becomes a
dependency of that library: the only thing it asks for is a `Describe` function template, which
compiles without any DearStorybook header. This page describes the contract every component
follows and walks through one complete component of the demo library.

Two texts are the authority for the rules below:

- the built-in component contract, which the MCP server serves as the first part of
  `dsb://conventions` (its source is `src/services/conventions_text.h`);
- your project's own rules, the Markdown file named by `conventionsFile` in
  `dearstorybook.json`. The server appends it to `dsb://conventions` under the heading
  "Project conventions". The demo's file is
  [`examples/demo/storybook/conventions.md`](../examples/demo/storybook/conventions.md).

Stories, the other half of the work, are described in [Writing stories](writing-stories.md).

## The four parts

Every component consists of four declarations, normally in one public header:

| Part | What it is |
| --- | --- |
| `<Name>Props` | An aggregate in which every member has a sensible default. Callers use C++20 designated initializers and name only what differs from the defaults. |
| `<Name>Result` | What happened this frame: clicked, changed, hovered. No callbacks. |
| The component function | `<Name>Result <Name>(const char* id, const <Name>Props& props = {})`. Immediate mode: called every frame. The first parameter is a stable Dear ImGui id. |
| `Describe` | `template <class V> void Describe(<Name>Props& p, V& v)`: lists the members for a generic visitor. |

A call site then reads like this:

```cpp
demo::ui::StatusBadge("##status", {.text = "Waiting for truck", .tone = demo::ui::Tone::Warning});
```

### Props

- The struct must stay an aggregate, default-constructible and copyable. `dsb::Component<Props>`
  checks the last two with a `static_assert`.
- Give every member a default initializer. The defaults are what the `Default` story shows and
  what the generated code leaves out.
- Keep it cheap to copy: `std::string_view` for text, `std::span<const T>` for lists, no heavy
  owned data. Stories copy props when they draw several variants.
- Member names appear in JSON args, in the controls panel, in the JSON Schema and in generated
  C++. The demo uses camelCase (`fullWidth`, `maxWidth`) and plain enumerator names
  (`Tone::Warning`); pick one style for your library and keep it.
- Lengths are logical pixels. The component multiplies them by the UI scale; the demo reads it
  from `theme.options.scale`.

### The component function

- The `id` is the Dear ImGui id, unique in the window (`"##save"`). Tests, the forced states of
  the workbench and automation find the component by it. Keep the label out of the id, so the
  label may change without the component losing its state.
- Read no global state besides your theme and what the props give you. In isolation the
  component then behaves exactly as in the application.
- An interactive component should submit one item, so that it takes keyboard focus and the
  forced states `hover`, `pressed` and `focus` have a clear target. The demo uses
  `ImGui::InvisibleButton(id, size, ImGuiButtonFlags_EnableNav)` and draws on top of it.

### The result

The result reports what the user did this frame. A controlled value (a checkbox's `checked`, a
text field's text) is returned in the result; the caller stores it and passes it back in the
props next frame. There are no callbacks.

### State

| Kind | Example | Rule |
| --- | --- | --- |
| Controlled (the caller holds it) | selected row, field value, open panel | Arrives in the props; changes are reported in the result. A story's render function writes them back to the props, and the controls follow. |
| Internal (Dear ImGui stores it by id) | scroll position, column width, collapsed group | Cleared when the story restarts. |
| Data (from a service) | grid rows, search results | Comes through an interface the caller passes; stories pass generated data. |

## Describe

`Describe` is a function template found by argument-dependent lookup, so it lives in the same
namespace as the props. `v.field(name, member)` registers one member and returns a builder whose
calls chain:

```cpp
template <class V>
void Describe(StatusBadgeProps& p, V& v) {
  v.field("maxWidth", p.maxWidth).range(0, 400).unit("px").doc("0 = no limit.");
}
```

Use the member's name as the field name. List the members in declaration order: generated code
uses designated initializers, which must follow that order.

| Builder call | Effect |
| --- | --- |
| `.doc(text)` | The description in the docs table, the JSON Schema `description` and the controls' tooltip. Give one to every member whose meaning is not obvious. |
| `.label(text)` | The label the controls panel shows instead of the name; the JSON Schema `title`. |
| `.range(min, max)` | A slider instead of a drag field, unless the range is wider than half of what the type holds (`.range(0, DBL_MAX)` stays a clamped drag field); `minimum` and `maximum` in the schema. |
| `.step(step)` | The step of drag fields and sliders, counted from the minimum; `multipleOf` (whole-number steps of integers from a minimum that is a multiple of the step) or `x-dsb-step` in the schema. |
| `.unit(unit)` | A suffix in the control and the docs; `x-dsb-unit` in the schema. |
| `.multiline()` | A multi-line text box. |
| `.options({...})` | Suggested values for a string; `examples` in the schema. |
| `.readonly()` | Shown but not editable; JSON args that change the field are rejected, while its own value may come back (a list element's, the value it had at that index). |
| `.hidden()` | Not shown in the controls panel; `x-dsb-hidden` in the schema. |

Value constraints (`range`, `step`, `unit`, `options`, `multiline`, `readonly`) also apply to the
elements of a list or optional field; `doc`, `label` and `hidden` apply to the field itself.

`.range()` is a hint for the controls and the schema. JSON args are checked against the C++ type
(an `int` field rejects `1e12`), not against the range. The schema and the docs also bound an
unsigned field at 0, and a type narrower than `int` (`std::uint8_t`) at its own limits.

### Member types

| Member type | Control | JSON args |
| --- | --- | --- |
| `bool` | checkbox | `true` / `false` |
| signed and unsigned integers | drag field; a slider with `.range()` | integer |
| `float`, `double` | drag field; a slider with `.range()` | number |
| `enum` / `enum class` | combo with the enumerator names | the enumerator name, e.g. `"Warning"` (its integer value is accepted too) |
| `std::string`, `std::string_view`, `const char*` | text field; `.multiline()`, suggestions with `.options()` | string |
| four `float` members `x, y, z, w` (`ImVec4` and look-alikes) | colour picker | `[r, g, b, a]`, or `"#RRGGBB"` / `"#RRGGBBAA"` |
| two `float` members `x, y` (`ImVec2` and look-alikes) | two number fields | `[x, y]` |
| a struct with its own `Describe` | collapsible group | object |
| `std::optional<T>` | "set" checkbox plus the control of `T` | the value, or `null` |
| `std::vector<T>`, `std::span<const T>` | list editor: add, remove, reorder | array (replaced as a whole) |

`char` and the other character types (`char8_t`, `char16_t`, `char32_t`, `wchar_t`) are text,
not numbers, and are not described; `signed char` and `unsigned char` count as integers. Any
other member type stops the build with a `static_assert` that lists the supported types, and so
does `std::vector<bool>`, whose elements are not addressable (use `std::span<const bool>`). For owned values such as exact decimals, see Text codecs below.

View members (`std::string_view`, `const char*`, `std::span`) need storage when the controls or
JSON args change them. The workbench owns that storage, so a props struct of views works
unchanged; there is nothing to do in the component.

### Text codecs

A story adapter can specialize `dsb::describe::TextCodec<T>` for a value class that has no
built-in mapping or `Describe`. Include the specialization before reflecting the type in every
translation unit. Keep application headers independent of DearStorybook.

```cpp
namespace dsb::describe {
template <>
struct TextCodec<app::Amount> {
  static std::string Print(const app::Amount& value) { return value.ToString(); }
  static Expected<app::Amount> Parse(std::string_view text) {
    if (auto amount = app::Amount::Parse(text)) {
      return *amount;
    }
    return MakeError(ErrorCode::kInvalidArgument, "Invalid amount");
  }
  static std::string Expression(std::string_view literal) {
    return "app::Amount::Parse(" + std::string(literal) + ").value()";
  }
};
}
```

Print a reversible single-line string without embedded NULs. Parse the entire string and return
a typed error for invalid input. The field tree holds the actual member. Controls keep the
draft until Enter or focus loss, and Escape discards it. A rejected edit leaves the member intact.
JSON uses a string, including inside an engaged optional. The C++ writer supplies an escaped
literal to `Expression` for snippets and saved stories. Use that literal unchanged in an
expression which constructs the original type.

### Enums

Enum values are exchanged by name everywhere: JSON args, deep links, MCP and the schema. Renaming
an enumerator is therefore a visible change. The names come from
[magic_enum](https://github.com/Neargye/magic_enum), which sees enumerators whose values lie in
`[-128, 127]`. For an enum outside that range, widen it with
`magic_enum::customize::enum_range<E>` or specialize `dsb::describe::EnumTraits<E>::Make()`
(`include/dsb/describe/enum_traits.h`).

### Groups and lists

A member whose type has its own `Describe` becomes a group; a `std::vector` or `std::span` of
such a type becomes a list of groups. The demo's data table describes its columns this way
(`examples/demo/ui/include/demo/ui/DataTable.h`):

```cpp
struct Column {
  std::string_view title;
  float width = 0.0F;  ///< In logical pixels; 0 shares out the width the fixed columns leave.
  Align align = Align::Left;
  bool sortable = false;  ///< The header sorts the rows by this column when clicked.
};

template <class V>
void Describe(Column& c, V& v) {
  v.field("title", c.title);
  v.field("width", c.width).range(0, 600).unit("px").doc("0 shares out the remaining width.");
  v.field("align", c.align).doc("Right for numbers, so their digits line up.");
  v.field("sortable", c.sortable);
}

struct DataTableProps {
  std::span<const Column> columns = kDataTableDefaultColumns;
  std::span<const DataRow> rows{};
  // ...
};

template <class V>
void Describe(DataTableProps& p, V& v) {
  v.field("columns", p.columns);
  v.field("rows", p.rows).doc("The stories generate them from the story's random generator.");
  // ...
}
```

## Worked example: the status badge

The demo library (`examples/demo/ui`, namespace `demo::ui`) depends on Dear ImGui alone. Its
status badge shows every part of the contract.

### The tone

`examples/demo/ui/include/demo/ui/Tone.h` defines the semantic colour several components share:

```cpp
/// The meaning a component conveys with colour. Colour is never the only signal: every toned
/// component says the same in words or with an icon.
enum class Tone {
  Neutral,  ///< No particular meaning.
  Info,     ///< Something worth knowing.
  Success,  ///< Something went well.
  Warning,  ///< Something needs attention soon.
  Danger,   ///< Something failed, or an action destroys data.
};
```

### The header

`examples/demo/ui/include/demo/ui/StatusBadge.h` holds the props, the result, the function and
`Describe`:

```cpp
#pragma once

#include <string_view>

#include "demo/ui/Tone.h"

namespace demo::ui {

struct StatusBadgeProps {
  std::string_view text = "Received";
  Tone tone = Tone::Info;
  bool filled = true;     ///< A tinted background; otherwise an outline.
  bool bold = false;      ///< Semibold text.
  float maxWidth = 0.0F;  ///< In logical pixels; 0 is no limit.
};

struct StatusBadgeResult {
  bool clicked = false;
  bool hovered = false;
  bool truncated = false;  ///< The text did not fit maxWidth.
};

/// A compact pill that names a status: a dot in the tone's colour, then the text. Text wider
/// than maxWidth ends in an ellipsis and shows in full in a tooltip. `id` is the Dear ImGui id,
/// unique in the window ("##status").
StatusBadgeResult StatusBadge(const char* id, const StatusBadgeProps& props = {});

template <class V>
void Describe(StatusBadgeProps& p, V& v) {
  v.field("text", p.text).doc("The status in words; colour alone never carries the meaning.");
  v.field("tone", p.tone).doc("The semantic colour.");
  v.field("filled", p.filled).doc("A tinted background; off draws an outline.");
  v.field("bold", p.bold).doc("Semibold text, for statuses that need attention.");
  v.field("maxWidth", p.maxWidth)
      .range(0, 400)
      .unit("px")
      .doc("Longer text ends in an ellipsis; 0 is no limit.");
}

}  // namespace demo::ui
```

### The implementation

`examples/demo/ui/src/StatusBadge.cpp` takes every colour and size from the theme, submits one
item, and shows truncated text in full in a tooltip:

```cpp
StatusBadgeResult StatusBadge(const char* id, const StatusBadgeProps& props) {
  const Theme& theme = CurrentTheme();
  const BadgeMetrics& metrics = theme.metrics.badge;
  const ToneColors& tone = theme.colors.ForTone(props.tone);
  StatusBadgeResult result;
  {
    const detail::ScopedFont font(props.bold ? theme.fonts.semibold : theme.fonts.regular,
                                  metrics.fontSize);
    const float chrome = (2.0F * metrics.paddingX) + metrics.dotSize + metrics.gap;
    const float limit = props.maxWidth > 0.0F ? props.maxWidth * theme.options.scale : FLT_MAX;
    const detail::FittedText text = detail::FitText(props.text, std::max(0.0F, limit - chrome));
    result.truncated = text.truncated;
    result.clicked = ImGui::InvisibleButton(id, ImVec2(chrome + text.width, metrics.height),
                                            ImGuiButtonFlags_EnableNav);
    result.hovered = ImGui::IsItemHovered();

    const ImVec2 min = ImGui::GetItemRectMin();
    const ImVec2 max = ImGui::GetItemRectMax();
    ImDrawList& list = *ImGui::GetWindowDrawList();
    detail::DrawBox(list, min, max, PillStyle(props, tone, result.hovered, theme.metrics));
    const float radius = metrics.dotSize * 0.5F;
    const ImVec2 dot(min.x + metrics.paddingX + radius, (min.y + max.y) * 0.5F);
    list.AddCircleFilled(dot, radius, detail::Faded(tone.indicator));
    const float text_left = min.x + metrics.paddingX + metrics.dotSize + metrics.gap;
    detail::DrawText(list, ImVec2(text_left, detail::CentredTextTop(min.y, metrics.height)),
                     tone.text, text);
  }
  if (result.truncated && ImGui::BeginItemTooltip()) {
    ImGui::TextUnformatted(props.text.data(), props.text.data() + props.text.size());
    ImGui::EndTooltip();
  }
  return result;
}
```

`CurrentTheme()` is the demo library's own theme, which the storybook's host adapter sets for
each mode (see [Modes and the host adapter](modes-and-host-adapter.md)). The `detail::` helpers
in `src/Draw.h` apply the style alpha, so the badge dims inside `ImGui::BeginDisabled` like the
stock widgets.

### The stories

`examples/demo/storybook/stories/StatusBadge.stories.cpp` registers the component and five
stories. The component's render function draws the badge and reports clicks:

```cpp
void DrawBadge(StatusBadgeProps& props, dsb::Ctx& ctx) {
  if (StatusBadge("##badge", props).clicked) {
    ctx.Action("clicked", props.text);
  }
}

const dsb::Component<StatusBadgeProps> kStatusBadge{
    .title = "Display/Status badge",
    .doc = kDoc,
    .render = DrawBadge,
    .stories = {
        {.name = "Default"},
        {.name = "Warning",
         .args =
             [](StatusBadgeProps& p) {
               p.tone = Tone::Warning;
               p.text = "Waiting for truck";
             }},
        // ... "Truncated long text", "All tones", "Outline"
    }};
```

[Writing stories](writing-stories.md) shows the whole file.

### What DearStorybook derives from it

From `Describe` alone, the storybook builds the controls, the docs, the JSON Schema and the code
snippets. With the demo built (`cmake --preset dev-headless && cmake --build --preset
dev-headless`), run these from the repository root:

```sh
build/dev-headless/examples/demo/storybook/demo_storybook schema display-status-badge
build/dev-headless/examples/demo/storybook/demo_storybook docs display-status-badge
```

The schema of the `tone` and `maxWidth` fields:

```json
"tone": {
  "description": "The semantic colour.",
  "type": "string",
  "enum": ["Neutral", "Info", "Success", "Warning", "Danger"],
  "default": "Info",
  "x-dsb-cppType": "Tone",
  "x-dsb-control": "combo"
},
"maxWidth": {
  "description": "Longer text ends in an ellipsis; 0 is no limit.",
  "type": "number",
  "minimum": 0.0,
  "maximum": 400.0,
  "default": 0.0,
  "x-dsb-cppType": "float",
  "x-dsb-control": "slider",
  "x-dsb-unit": "px"
}
```

The props table of the docs:

```markdown
| Prop | Type | Default | Constraints | Description |
| --- | --- | --- | --- | --- |
| `text` | `std::string_view` | `"Received"` |  | The status in words; colour alone never carries the meaning. |
| `tone` | `Tone` | `"Info"` | one of: Neutral, Info, Success, Warning, Danger | The semantic colour. |
| `filled` | `bool` | `true` |  | A tinted background; off draws an outline. |
| `bold` | `bool` | `false` |  | Semibold text, for statuses that need attention. |
| `maxWidth` | `float` | `0.0` | range 0–400 px | Longer text ends in an ellipsis; 0 is no limit. |
```

And the snippet of the `Warning` story, which names only the fields that differ from the
defaults:

```cpp
StatusBadge("##id", {.text = "Waiting for truck", .tone = Tone::Warning});
```

The function name in snippets is the props type's name without the trailing `Props`. Set
`.function` on the `dsb::Component` when your function is named differently.

## A controlled component

The demo checkbox shows the controlled pattern. The result carries the value after this frame:

```cpp
struct CheckboxResult {
  bool changed = false;  ///< The user toggled the box this frame.
  bool checked = false;  ///< The value after this frame: write it back into the props.
  bool hovered = false;
};
```

and the story's render function writes it back into the live props, so the canvas and the
controls panel agree (`examples/demo/storybook/stories/Checkbox.stories.cpp`):

```cpp
void DrawCheckbox(CheckboxProps& props, dsb::Ctx& ctx) {
  const ui::CheckboxResult result = Checkbox("##checkbox", props);
  if (result.changed) {
    props.checked = result.checked;
    props.indeterminate = false;
    ctx.Action("toggled", result.checked ? "checked" : "unchecked");
  }
}
```

## The demo's own rules

`examples/demo/storybook/conventions.md` adds rules for the demo library on top of the contract.
In short:

- One public header per component in `include/demo/ui/`, one source in `src/`.
- Every colour and size comes from `CurrentTheme()`: colours by role from `theme.colors`
  (`ForTone(tone)` for semantic colours), sizes from `theme.metrics`. A component never contains
  a colour or pixel literal.
- Font sizes stay unscaled; Dear ImGui scales fonts itself.
- Text that may not fit ends in an ellipsis and shows in full in a tooltip.
- Colour never carries meaning alone: a toned component also says it in words or with an icon.
- The library never includes a `dsb/` header. The CTest test
  `Layering.DemoUiHasNoDearStorybookIncludes` checks it.

## When a component is done

The built-in contract ends with this checklist: a component is done when it has a `Describe`, a
`Default` story, at least one real use-case story, green tests and reviewed snapshots. The
contract also asks for a `.play` script for interactive components; stories can declare one, but
the test runner does not run play scripts yet (see
[Writing stories](writing-stories.md#play-scripts-and-budgets)).

## Working with an AI agent

The MCP server serves the same contract to agents (`dsb://conventions`), offers the
`new_component` and `review_component` prompts and a skill with the same workflows. See
[MCP](mcp.md).
