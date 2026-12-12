# ADR 0002: One templated visitor, a runtime field tree for everything else

## Status

Accepted. Implemented in `dsb_describe` (`include/dsb/describe/`) and `dsb_controls` for
version 0.1.0.

## Context

From every component's props type, DearStorybook needs several things:

- editable controls in the GUI;
- JSON in and out: `shot --args`, MCP arguments, deep links, the args a render reports back;
- a JSON Schema for `schema`, `get_story` and the MCP resources;
- a C++ snippet of the current props for the Code panel, and the code of a saved story;
- a props table for the Docs panel and the Markdown docs;
- structural edits of lists and optionals.

C++20 has no reflection. Props types belong to the application's component library, which must
not depend on DearStorybook. Props must stay aggregates, so that stories can use designated
initializers. And every `*.stories.cpp` file instantiates whatever templates the props machinery
uses, so heavy templates cost compile time and memory in every story file.

## Decision

A props type describes itself with a `Describe` function found by argument-dependent lookup,
written as a template over the visitor:

```cpp
template <class V>
void Describe(StatusBadgeProps& p, V& v) {
  v.field("text", p.text).doc("The status in words.");
  v.field("maxWidth", p.maxWidth).range(0, 400).unit("px");
}
```

DearStorybook runs it with exactly one visitor type, `describe::Reflector`. For each member,
`Reflector::field` classifies the C++ type into one of eleven `FieldKind`s (bool, int, uint,
float, enum, string, color, vec2, group, optional, list) and appends a `Field`: name, JSON
pointer path, kind, C++ type spelling, metadata from the builder chain (`doc`, `range`, `step`,
`unit`, `multiline`, `options`, `hidden`, `label`, `readonly`), the member's address, and a
pointer to a `FieldOps` table of type-erased operations, one static instance per C++ type (get,
set, engage an optional, resize a list, rebuild children, element and type prototypes). Groups,
engaged optionals and list elements become children. The result is a `FieldTree`.

Everything else is ordinary, non-template code over the tree, compiled once in the library:

- `ToJson`, `ToJsonDiff` and `ApplyJson` (errors carry the JSON pointer and suggest the nearest
  field name);
- `BuildJsonSchema` (with `x-dsb-*` hints for the control, unit, step and C++ type);
- `BuildCppSnippet` and `BuildSavedStoryCode`;
- `BuildDocsRows` and `ChooseControl`;
- `controls::DrawControls` in `dsb_controls`.

Members that only view their data (`std::string_view`, `const char*`, `std::span<const T>`) get
storage from `ArgBuffers`, keyed by the member's address: a write copies the value there and
re-points the view. Structural edits (adding, removing or moving list elements, engaging an
optional, resetting a container) change which fields exist. `DrawControls` therefore does not
apply them; it returns the whole args JSON after the edit, and the caller resets the props
instance and applies that JSON. Enums are reflected through magic_enum by default
(`EnumTraits<E>` can be specialized) and are serialized by name everywhere.

## Consequences

- Per props type, the compiler instantiates only the reflector and the `FieldOps` tables. The
  controls, codecs, schema and snippet code is compiled once and unit-tested against fixture
  props.
- The component library needs no DearStorybook header; `Describe` is a template over `V`.
- All outputs agree, because they read the same tree: the same names, defaults, ranges and
  units in the controls, the schema, the docs and the snippets. JSON pointers address fields the
  same way in every error message.
- Fields point into a live props instance, so the Controls panel edits exactly the props the
  story draws with, and a story that writes controlled state back to its props shows the change
  in the controls.
- A structural change invalidates field pointers, and code must reflect again. A structural edit
  in the GUI costs one JSON round trip, which also rebuilds every view buffer.
- Only the built-in kinds are supported: `bool`; signed and unsigned integers; `float` and
  `double`; enums; `std::string`, `std::string_view` and `const char*`; structs with float members
  `x, y, z, w` (colours) or `x, y` (2D vectors); nested structs with their own `Describe`;
  `std::optional<T>`; `std::vector<T>` and `std::span<const T>`. An unmapped type fails with a
  `static_assert`; `std::vector<bool>` is rejected with an explanation. A `TextCodec<T>` specialization
  maps an owned application value to the string kind. Its field operations parse before assigning
  the member and generate a typed C++ expression from the escaped literal. The single-line
  control defers assignment until commit so normalization cannot destroy an unfinished edit.
- Colours and 2D vectors are recognized by shape, so `ImVec4` and `ImVec2` work without
  `dsb_describe` including ImGui, and any struct of the same shape is treated the same way.
- Enum reflection inherits magic_enum's limits: values in [-128, 127] unless
  `magic_enum::customize::enum_range<E>` widens the range.

The contract itself is documented in [writing-components.md](../writing-components.md).

## Alternatives considered

- **A templated visitor per output** (one for controls, one for JSON, one for the schema, ...):
  every story file would instantiate all of them, with more compile time and memory, and each
  output would be harder to unit-test in isolation.
- **Macros or a code generator that declare the fields**: the story API avoids macros (see
  decision D4 in the [design](../design.md#3-key-decisions)), and a generator would add a build
  step to every consumer.
