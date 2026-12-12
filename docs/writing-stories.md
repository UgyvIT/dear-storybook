# Writing stories

A story is a named starting point for a component's props: "Default", "Warning", "Truncated long
text". Every story appears in the workbench, is listed by the command line and the MCP server,
and is a test case in every mode it is tested in. This page covers the story file, the
declaration API, ids, args, the story context, forced states, viewports and the per-story test
settings.

The components themselves are described in [Writing components](writing-components.md).

## The story file

Put the stories of one component in one file, `<Component>.stories.cpp`, next to the other story
files of the storybook. The demo keeps them in `examples/demo/storybook/stories/`. A complete
file, `StatusBadge.stories.cpp`:

```cpp
// Stories of demo::ui::StatusBadge: the default, a warning, text beyond maxWidth, every tone,
// and the outline style.

#include "demo/ui/StatusBadge.h"

#include <string_view>

#include <imgui.h>

#include "dsb/dsb.h"

namespace demo::storybook {
namespace {

using ui::StatusBadge;
using ui::StatusBadgeProps;
using ui::Tone;

constexpr std::string_view kDoc =
    R"md(A status badge names the state of something, such as an order or a build, in a few words. The
tone colours the dot and the text, but the words carry the meaning, so the badge reads the same
without colour.

Badges are filled with a quiet tint by default; outlined badges suit dense tables where many
tints would be loud. Set `maxWidth` where space is tight: longer text ends in an ellipsis and
shows in full in a tooltip.

```cpp
demo::ui::StatusBadge("##status", {.text = "Waiting for truck", .tone = demo::ui::Tone::Warning});
```
)md";

void DrawBadge(StatusBadgeProps& props, dsb::Ctx& ctx) {
  if (StatusBadge("##badge", props).clicked) {
    ctx.Action("clicked", props.text);
  }
}

// Every tone, filled in the first row and outlined in the second; the names are the texts.
void DrawAllTones(StatusBadgeProps& props, dsb::Ctx& ctx) {
  for (const bool filled : {true, false}) {
    ImGui::PushID(filled ? "filled" : "outline");
    for (const Tone tone : dsb::EnumValues<Tone>()) {
      StatusBadgeProps shown = props;
      shown.tone = tone;
      shown.filled = filled;
      shown.text = dsb::EnumName(tone);
      if (tone != Tone::Neutral) {
        ImGui::SameLine();
      }
      if (StatusBadge(dsb::Id(tone), shown).clicked) {
        ctx.Action("clicked", shown.text);
      }
    }
    ImGui::PopID();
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
        {.name = "Truncated long text",
         .doc = "Text beyond maxWidth ends in an ellipsis; hovering shows all of it.",
         .args =
             [](StatusBadgeProps& p) {
               p.text = "Waiting for the truck from the northern warehouse";
               p.maxWidth = 160.0F;
             }},
        {.name = "All tones", .doc = "Every tone, filled and outlined.", .render = DrawAllTones},
        {.name = "Outline",
         .args =
             [](StatusBadgeProps& p) {
               p.filled = false;
               p.tone = Tone::Success;
               p.text = "Delivered";
             }},
    }};

}  // namespace
}  // namespace demo::storybook
```

The pattern:

1. Include the component's header and `dsb/dsb.h`, which brings everything a story file needs:
   `dsb::Component`, `dsb::Story`, `dsb::Ctx`, `dsb::ExtraStories`, `dsb::Play` and the enum
   helpers.
2. Put everything in an anonymous namespace. Nothing in a story file is referenced from outside.
3. Write the component's Markdown docs as a raw string. They appear in the workbench's Docs tab,
   in `docs`, and in the MCP resource `dsb://components/{id}`.
4. Write the render functions.
5. Declare one `dsb::Component<Props>` object.

List every story file in the `STORIES` of `dsb_add_storybook` (see [Integration](integration.md)).
Helper sources that the stories share, such as the demo's `DataTableRows.cpp`, go in the same
list.

### No macros

Stories are declared with plain aggregates and C++20 designated initializers. The
`dsb::Component` object registers itself when it is initialized, before `main` runs, through its
last member. `dsb_add_storybook` compiles the story files into an object library, so the linker
cannot drop these objects. The only macro in the story API is `DSB_REGISTER_HOST_ADAPTER`, which
belongs to the host adapter, not to stories.

## `dsb::Component<Props>`

`include/dsb/core/component.h`:

| Member | Type | Meaning |
| --- | --- | --- |
| `title` | `std::string_view` | `"Category/Name"`: the category path and the component name, separated by `/`. Required. |
| `doc` | `std::string_view` | Markdown docs of the component. |
| `function` | `std::string_view` | The function name in generated code. Default: the props type's name without `Props`. |
| `render` | `std::function<void(Props&, Ctx&)>` | Draws the component for its stories. |
| `stories` | `std::vector<Story<Props>>` | The stories, in the order they are listed. |
| `decorators` | `Decorators` | Background zone, padding and container width for every story. |
| `source`, `registration` | | Internal. Never set them. `registration` must stay the last member. |

A component without stories gets an implicit `Default` story.

## `dsb::Story<Props>`

`include/dsb/core/story.h`:

| Member | Type | Meaning |
| --- | --- | --- |
| `name` | `std::string_view` | The story's name; part of its id. Required. |
| `doc` | `std::string_view` | Markdown, shown with the story. |
| `args` | `std::function<void(Props&)>` | Changes `Props{}` into this story's args. |
| `render` | `std::function<void(Props&, Ctx&)>` | Replaces the component's render function for this story. |
| `play` | `std::function<void(Play&)>` | An interaction script; see below. |
| `modes` | `std::vector<std::string_view>` | Test modes instead of the project's defaults. |
| `budget` | `Budget` | Performance limits; see below. |
| `decorators` | `Decorators` | Applied over the component's decorators. |
| `snapshot` | `SnapshotOptions` | Snapshot tolerance or skipping. |
| `forced` | `ForcedState` | Initial interaction flags, such as `.forced = {.hover = true}`. |

The harness uses the story's initial flags when the session has no forced flags. A nonempty
selection replaces the entire set. Clearing it (`none`) restores the story's defaults. Mark the
target with `ctx.MarkTarget()` as usual. The same flags drive the pointer and `ctx.Forced()`.

Every story needs something to draw: the component's `render` or its own.

## Ids and names

The registry derives ids from the title and the story name:

- component id: the slug of the title. `"Display/Status badge"` becomes `display-status-badge`.
- story id: `<component id>--<story slug>`. `"Truncated long text"` becomes
  `display-status-badge--truncated-long-text`.

Slugs are lower-case ASCII. Letters are transliterated (`"Kijelzők/Állapotcímke"` becomes
`kijelzok-allapotcimke`), apostrophes and the Cyrillic hard and soft signs vanish (`"Don't"`
becomes `dont`, `"Мальчик"` becomes `malchik`), and every other run of
characters (spaces, slashes, punctuation, scripts without a transliteration) becomes one `-`.
`"Loading (skeleton)"` becomes `loading-skeleton`. Because a slug never contains `--`, the
separator in a story id is unambiguous.

Story ids name deep links, baseline directories (`__snapshots__/<story-id>/`), `--filter`
arguments and MCP arguments. Renaming a story renames its baselines, so treat names as stable.

Names are trimmed. The title's last segment is the component name; everything before the last `/`
is the category (it may be empty). The workbench groups components by category.

Naming conventions, from the built-in contract and the demo's rules:

- The first story shows the props' defaults and sets no args. Call it `Default`, or after the
  state the defaults show (`Unchecked`, `Off`, `Empty`).
- Then one story per variant and per state, named after it (`Secondary`, `Loading`,
  `Disabled`), and stories for the edges: empty and very long text, every enum value, both ends
  of every range.
- One overview story with a custom render shows every variant (`All variants`, `All tones`).

### Registration errors

A component without a title, a story without a name, a story with nothing to draw, two stories
whose names give the same id, or two components whose titles give the same id are registration
errors. They cannot be reported during static initialization, so the registry keeps them, and
every command of the storybook then refuses to run:

```text
error: Stories 'Long text' and 'Long  text' of 'Display/Status badge' have the same id 'display-status-badge--long-text'
The storybook's registrations conflict; fix the registrations above.
```

The exit code is 4 (see [Command line](cli.md#exit-codes)).

## Args

A story's args are `Props{}` changed by its `.args` function. Change only what the story is
about:

```cpp
{.name = "Warning",
 .args =
     [](StatusBadgeProps& p) {
       p.tone = Tone::Warning;
       p.text = "Waiting for truck";
     }},
```

The render function receives the live props, not a copy. That has two consequences:

- A controlled component writes its new value back (`props.checked = result.checked;`), and the
  workbench's controls follow the canvas. See the checkbox in
  [Writing components](writing-components.md#a-controlled-component).
- A render function that draws several variants must copy the props before changing them, as
  `DrawAllTones` does with `StatusBadgeProps shown = props;`.

### Enum helpers

`include/dsb/core/enum_helpers.h` serves overview stories:

| Helper | Returns |
| --- | --- |
| `dsb::EnumValues<E>()` | Every enumerator in ascending value order. |
| `dsb::EnumName(value)` | The enumerator's name (`"Warning"`), or an empty view. |
| `dsb::Id(value)` | A stable hidden Dear ImGui id per enumerator (`"##Warning"`), so variants drawn in a loop do not collide. |

### Args from outside

Every front end can override a story's args with JSON. Members that are not given keep the
story's values:

```sh
demo_storybook shot display-status-badge--default --args '{"tone": "Danger", "text": "Failed"}'
demo_storybook shot display-status-badge--default --args @badge-args.json
```

The same JSON goes into the MCP tools' `args` argument and the `gui --args` option, and the
workbench's controls panel edits the same values. The JSON form of each member type is in
[Writing components](writing-components.md#member-types). Errors name the member: an unknown
field suggests the closest name, and an unknown enumerator lists the valid ones:

```text
error: 'tone' has no enumerator 'Purple' (one of: Neutral, Info, Success, Warning, Danger) (at /tone)
```

`get_story` (MCP) and `schema <story-id>` (CLI) return the JSON Schema of a story's args with the
story's values as defaults.

## The story context

The second parameter of a render function, `dsb::Ctx` (`include/dsb/core/ctx.h`), is everything a
story may use besides its props:

| Call | Use |
| --- | --- |
| `ctx.Action(name, payload)` | Report a user event, such as `ctx.Action("clicked", props.text)`. It shows in the Actions panel and in the `actions` of `render` and `shot --metrics`. |
| `ctx.Log(level, text)` | Log a line. A line at `warn` or above fails the smoke test. |
| `ctx.MarkTarget()` | The last Dear ImGui item becomes the target of forced states. |
| `ctx.CurrentMode()` | The mode the story is drawn in. |
| `ctx.Forced()` | The forced states; see below. |
| `ctx.Time()` | Seconds since the story started, advanced by a fixed step. |
| `ctx.Frame()` | The frame number. |
| `ctx.ReducedMotion()` | True when the mode asks for reduced motion: jump animations to their end state. |
| `ctx.Rng()` | A random generator, seeded identically for every render of the story. |

Stories must be deterministic. Never read the wall clock, files or global random state in a
story: take time from `ctx.Time()` and random numbers from `ctx.Rng()`. The demo's data table
generates its rows from `ctx.Rng()`, so every snapshot shows the same customers:

```cpp
void DrawCustomers(DataTableProps& props, dsb::Ctx& ctx) {
  if (props.rows.empty()) {
    props.rows = CustomerRows(ctx.Rng());
  }
  Show(props, ctx);
}
```

## Forced states

The workbench, `shot --state` and the MCP `render` tool can force interaction states onto a
story, so that hover, focus or disabled looks can be reviewed without driving the mouse:

| State | Effect |
| --- | --- |
| `hover` | The mouse rests on the centre of the target. |
| `pressed` | The left button is held on the target as well. |
| `focus` | The target takes keyboard focus, and the focus ring is always visible. |
| `disabled` | The whole story is drawn inside `ImGui::BeginDisabled`. |
| `loading` | Only reported through `ctx.Forced().loading`. |
| `error` | Only reported through `ctx.Forced().error`. |

The target is the item the story marks with `ctx.MarkTarget()`, or else the last item it submits.
The button overview marks its first button:

```cpp
if (size == ui::Size::Small && variant == ButtonVariant::Primary) {
  ctx.MarkTarget();
}
```

`loading` and `error` have no generic meaning, so map them onto the props in the component's
render function. The demo button does it for `loading`:

```cpp
void DrawButton(ButtonProps& props, dsb::Ctx& ctx) {
  ButtonProps shown = props;
  shown.loading = props.loading || ctx.Forced().loading;
  if (Button("##button", shown).clicked) {
    ctx.Action("clicked", props.label);
  }
}
```

Forced states are a review tool: the test runner draws stories without them. A state that must
be covered by snapshots needs its own story, such as the demo's `Disabled` and `Loading`
stories.

From the command line, give a comma-separated list:

```sh
demo_storybook shot actions-button--default --state hover,focus -o hover.png
```

## Viewports, layout and background

By default a story is drawn in an `auto` viewport: the image is cropped to the story's windows
(open popups and tooltips included) plus the padding, on a canvas of at most 1280 x 800 logical
pixels. While the pointer is on the story, or the story has the keys, the workbench's canvas
keeps it where it was: a popup or tooltip it opens grows the image beyond it, and the image is
centred whole again once the story is left. A fixed viewport draws the story on a canvas of
exactly that size:

| Viewport | Size in logical pixels |
| --- | --- |
| `auto` | fits the content (default) |
| `phone` | 390 x 844 |
| `tablet` | 820 x 1180 |
| `laptop` | 1366 x 768 |
| `desktop` | 1920 x 1080 |
| `WxH`, e.g. `800x600` | any size up to 8192 per side |

The image is the viewport times the mode's scale: `phone` at scale 150 is a 585 x 1266 PNG. The
host adapter can offer other presets (see [Modes and the host adapter](modes-and-host-adapter.md)).

A viewport is part of the mode, so a story that must be tested on a phone names it in its
`.modes` (next section). The demo's data table:

```cpp
{.name = "Phone viewport",
 .doc = "Three columns on a 390 px wide phone, in both schemes.",
 .args = [](DataTableProps& p) { p.columns = kPhoneColumns; },
 .render = DrawOnPhone,
 .modes = {"dark,phone", "light,phone"}},
```

`dsb::Decorators` (`include/dsb/core/decorators.h`) control how the canvas presents a story.
Story decorators apply over the component's, field by field:

| Field | Meaning |
| --- | --- |
| `background` | A background zone of the host: `surface` (default), `sunken`, `frame` or `transparent`. |
| `padding` | Logical pixels around the story; default 16. |
| `container_width` | The logical width the story is laid out in, like a card or a column. |

Components that fill the available width need a container; the demo gives its table one:

```cpp
const dsb::Component<DataTableProps> kDataTable{
    .title = "Data/Data table",
    // ...
    .decorators = {.container_width = 560.0F}};
```

and narrows it for one button story:

```cpp
{.name = "Long label",
 .doc = "A full-width button in a narrow container shortens its label.",
 .args = [](ButtonProps& p) { /* ... */ },
 .decorators = {.container_width = 240.0F}},
```

## Test modes

Every story is tested in the project's default modes (`defaultModes` in `dearstorybook.json`).
A story's `.modes` replace them for that story. Each entry is a mode matrix expression, so
`{"dark,light,phone"}` is the same as `{"dark,phone", "light,phone"}`. The syntax is in
[Modes and the host adapter](modes-and-host-adapter.md#mode-matrices).

When `test` is given explicit modes (`--modes`, `--theme`, `--scale`, ...), or `run_tests` is
given `modes`, those modes apply to every story, and the stories' own modes are ignored.

## Snapshot options

`dsb::SnapshotOptions` (`include/dsb/core/snapshot_options.h`) refine the project's diff
settings for one story:

| Field | Meaning |
| --- | --- |
| `skip` | Smoke-tested but never compared with a baseline. |
| `skip_reason` | Shown in the reports when skipped. |
| `threshold` | Per-pixel colour distance, 0 (exact) to 1. |
| `max_diff_ratio` | Share of pixels allowed to differ. |
| `max_diff_pixels` | Number of pixels allowed to differ. |

```cpp
{.name = "Animated",
 .snapshot = {.skip = true, .skip_reason = "The spinner has no end state"}},
```

Rendering is deterministic, so prefer fixing a flaky story to loosening its tolerance. See
[Visual testing](visual-testing.md#diffs-and-tolerances).

## Play scripts and budgets

Two story members are declared and reported but not yet enforced:

- `.play` takes an interaction script (`dsb::Play`: `Click`, `Hover`, `Type`, `Wait`,
  `ExpectAction`). Stories with one show `yes` in the `PLAY` column of `list` and
  `"hasPlay": true` in JSON. The play runner does not exist yet, so scripts are not run.
- `.budget` (`dsb::Budget`: `max_render_ms`, `max_vertices`, `max_draw_commands`) is reported by
  `get_story`. The test runner does not check it yet.

## More stories in the same file: `dsb::ExtraStories`

`dsb::ExtraStories<Props>` (`include/dsb/core/extra_stories.h`) adds stories to a component
declared earlier in the same file, without touching the component's declaration:

```cpp
static const dsb::ExtraStories<StatusBadgeProps> kSavedStatusBadgeWaiting{
    .component = "Display/Status badge",  // title or id
    .from = "Warning",                    // optional: the story to inherit from
    .stories = {{.name = "Waiting", .args = [](StatusBadgeProps& p) { p.text = "Waiting"; }}},
};
```

- The stories follow the component's own and share its render function and decorators.
- A story that leaves its render function, decorators, modes, budget or snapshot settings at the
  default takes them from the `from` story. Docs, args and play scripts are never inherited.
- Declare it after the component, in the same file: static objects are initialized in a defined
  order only within one file.
- An unknown component, other props, an unknown `from` story, a story without a name or with an
  id the component already has adds none of the stories and is a registration error.

### Saved stories

This is the form in which DearStorybook writes stories for you. "Save as story" in the
workbench's Controls panel, and the MCP tool `save_story` (with `--allow-write`), turn the current
args into a new story. They generate a block like this one, which assigns the whole props, so the
args describe the story completely:

```cpp
// dsb:saved-story display-status-badge--waiting-for-truck
namespace demo::ui {
static const dsb::ExtraStories<StatusBadgeProps> kSavedDisplayStatusBadgeWaitingForTruck{
    .component = "Display/Status badge",
    .from = "Warning",
    .stories = {{.name = "Waiting for truck",
                 .args = [](StatusBadgeProps& props) {
                   props = {.text = "Waiting for truck", .tone = Tone::Warning};
                 }}},
};
}  // namespace demo::ui
```

The code opens the namespaces the props type is declared in, because it names the type and its
enums from there. Saving therefore needs props declared at namespace scope: for props declared
inside a class, such as `Card::Props`, the code would open a namespace named `Card` and not
compile. Write such stories by hand.

The code is always returned for review. It is appended to the component's story file only when
asked for, and only when that file lies under `storiesDir` of `dearstorybook.json`; without a
`storiesDir`, saving is refused. The marker line `// dsb:saved-story <id>` prevents appending the
same story twice. Rebuild the storybook to load the new story.
