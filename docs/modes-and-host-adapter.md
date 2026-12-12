# Modes and the host adapter

A mode is one combination of the axes a component is drawn and tested in: theme, accent,
density, locale, scale, viewport and reduced motion. DearStorybook knows nothing about your
theme, so a small class in your storybook, the host adapter, turns a mode into your UI library's
look. This page describes modes, their string syntax, mode matrices, and how to write a host
adapter, with the demo's adapter as the example.

## The axes

`dsb::Mode` (`include/dsb/core/mode.h`):

| Axis | Default | Values |
| --- | --- | --- |
| theme | `dark` | names the host adapter offers |
| accent | `default` | names the host adapter offers |
| density | `normal` | names the host adapter offers |
| locale | `en` | names the host adapter offers |
| scale | `100` | any percentage from 25 to 400 |
| viewport | `auto` | `auto`, a preset of the host (`phone`, `tablet`, `laptop`, `desktop` by default), or `WxH` up to 8192 per side |
| reduced motion | off | on or off |

Theme, accent, density and locale are plain names. Which names exist is up to the host adapter
(its `ModeSpace`, below). A mode that names a value the host does not offer is rejected with a
message that lists the valid values. A default the host does not offer gives way to the first
value it lists on that axis: for a host whose themes are `day` and `night`, the default theme is
`day`, in mode strings, tests and the workbench alike.

Without a host adapter, the built-in default adapter offers:

| Axis | Values |
| --- | --- |
| theme | `dark`, `light` |
| accent | `default`, `violet`, `teal`, `amber`, `rose` |
| density | `compact`, `normal`, `spacious` |
| locale | `en` |

The demo's adapter offers themes `dark`, `light` and `high-contrast`, accents `default`, `blue`,
`teal` and `violet`, and the same densities and locale.

## Mode strings

Every front end takes a mode as a string of comma-separated tokens, in any order, ignoring ASCII
case:

```sh
demo_storybook shot actions-button--default --mode light,compact,150
demo_storybook shot data-data-table--ten-rows --mode high-contrast,phone
demo_storybook gui --story inputs-checkbox--checked --mode dark,spacious,reduced-motion
```

| Token | Sets |
| --- | --- |
| `150` or `150%` | the scale |
| `390x844` | the viewport, a custom size |
| `phone`, `tablet`, `laptop`, `desktop`, `auto` | the viewport, a preset or content-sized |
| `reduced-motion`, `motion` | reduced motion on, or off |
| `light`, `compact`, ... | a bare word: looked up among the themes, densities, accents and locales of the host |
| `theme=light`, `accent=`, `density=`, `locale=`, `scale=`, `viewport=` | an explicit axis |
| `motion=reduced`, `motion=full` | reduced motion on, or off |

Any axis left out keeps its default, so `light` is `light,normal,100`. The rules that keep one
string unambiguous:

- One mode string is one mode. Setting an axis twice (`dark,light`) is an error; use a mode matrix
  for several modes.
- A bare word that two axes share must be written with its axis: if a host had a theme and an
  accent both called `ocean`, write `theme=ocean`. The same holds for a viewport preset named like a
  density (`viewport=compact`), a scale (`viewport=720`) or a motion word.
- Unknown words are errors that suggest the closest valid word and list every valid value:

```text
error: Unknown mode token 'ligth'; did you mean 'light'? Valid: themes (dark, light, high-contrast), densities (compact, normal, spacious), accents (default, blue, teal, violet), locales (en), a scale (150 or 150%), a viewport (phone, tablet, laptop, desktop, auto or WxH), reduced-motion or motion
error: Unknown theme 'ocean' (valid: dark, light, high-contrast) (at theme=ocean)
```

Names are stored in the spelling the host uses, so `LIGHT` and `light` are the same mode.

### Canonical form and mode ids

Tools print a mode in its canonical form: theme, density and scale always, then every other axis
that differs from the default:

| Mode | Canonical form | Mode id |
| --- | --- | --- |
| the default | `dark,normal,100` | `dark-normal-100` |
| `compact,150,light` | `light,compact,150` | `light-compact-150` |
| `dark,phone` | `dark,normal,100,phone` | `dark-normal-100-v.phone` |
| `800x600` | `dark,normal,100,800x600` | `dark-normal-100-v.800x600` |
| `teal,reduced-motion` | `dark,normal,100,teal,reduced-motion` | `dark-normal-100-a.teal-rm` |

The mode id names baseline files: `<snapshotDir>/<story-id>/<mode-id>.png`. It is
`<theme>-<density>-<scale>`, then `-a.<accent>`, `-l.<locale>`, `-v.<preset or WxH>` and `-rm`
for the axes that differ from the built-in defaults: accent `default`, locale `en`, the auto
viewport and full motion. Unlike in mode strings, a host's own defaults do not count, so the ids
of one story stay the same when the host changes its default mode.

## Mode matrices

Where a list of modes is wanted, DearStorybook takes mode matrix expressions:

- Within one expression, tokens of the same axis are alternatives, and different axes combine as
  a cartesian product. `dark,light,100,150` is four modes; `light,compact,125` is one.
- Several expressions, given as separate entries or separated by `;` in one entry, are united; empty ones are left out.
  `dark;light` is two modes.
- Axis lists add alternatives to every expression. `test --modes dark,light --scale 100,150` is
  four modes; `--theme dark,light --density compact` alone is two.
- Duplicates are removed; the order is stable (expressions in turn, and within one the axes vary
  in the order theme, accent, density, locale, scale, viewport, motion, the last fastest).
- One matrix expands to at most 256 modes.

Mode matrices are accepted by:

| Where | What |
| --- | --- |
| `defaultModes` in `dearstorybook.json` | the modes every story is tested in |
| a story's `.modes` | the modes that story is tested in instead |
| `test --modes EXPR` (repeatable) and `--theme`, `--accent`, `--density`, `--locale`, `--scale`, `--viewport` | modes for every story of one run |
| MCP `render_matrix`: `modes` and `themes`, `accents`, `densities`, `locales`, `scales`, `viewports` | one contact sheet |
| MCP `run_tests`: `modes` | modes for every story of one run |

### Default test modes

Without `defaultModes` in the config, `test` uses `dark`, `light`, `dark,compact`,
`dark,spacious`, `dark,150` and `dark,200`. The demo's `dearstorybook.json` adds
`high-contrast`:

```json
"defaultModes": [
  "dark",
  "light",
  "high-contrast",
  "dark,compact",
  "dark,spacious",
  "dark,150",
  "dark,200"
]
```

## Background zones

The canvas behind a story is cleared with a background zone: `surface` (the default), `sunken`,
`frame` or `transparent`. A story picks one with its decorators, and `shot --background` and the
MCP `background` argument override it. `transparent` produces a PNG with an alpha channel; the
other zones are opaque. The colours come from the host adapter, or else from the Dear ImGui
style: `surface` is `WindowBg`, `sunken` is `FrameBg`, `frame` is `PopupBg`. A host whose
`ModeSpace` lists no backgrounds clears each story with its decorator's zone, else `surface`,
and the workbench offers no background picker.

## The host adapter

`dsb::HostAdapter` (`include/dsb/core/host_adapter.h`) is the host project's knowledge of its own
look. DearStorybook gives every story render its own Dear ImGui context and calls the adapter on
it:

| Method | When | What to do |
| --- | --- | --- |
| `LoadFonts(float scale)` | once per context, first | Add your fonts to the current context's atlas. |
| `ApplyMode(const Mode& mode)` | when the context is made, and again before a frame whenever another story's context ran in between | Apply theme, accent, density, scale and locale to the current context. |
| `BeginFrame(float dt)` | at the start of every story frame | Optional; per-frame work such as animation clocks. |
| `EndFrame() noexcept` | once after each successful `BeginFrame`, even when the frame fails | Release per-frame state such as a translation scope. |
| `Modes()` | when modes are parsed and pickers are filled; the workbench window keeps the answer it got at its start | Return the values you support on each axis (`ModeSpace`), the same every time. |
| `BackgroundColor(std::string_view zone)` | when the canvas is cleared | Optional; the packed RGBA (`IM_COL32` layout) of a background zone, or `std::nullopt` for the default. |

`EndFrame` runs with the same context current, before rasterization, background lookup and
capture. Deferred callbacks must own any data they still need. Release host state without
calling ImGui because a failed frame can leave the context unusable. If `BeginFrame` throws,
it must roll back its own changes. Existing adapters inherit a no-op. Rebuild both the library
and adapters together when adopting this virtual interface.

`ApplyMode` runs again whenever another session drew in between, so state the adapter keeps in
globals (such as a "current theme" of your UI library) always belongs to the context being drawn.

### Registering the adapter

Put the adapter in its own source file and register it once:

```cpp
DSB_REGISTER_HOST_ADAPTER(demo::storybook::DemoAdapter)
```

The macro defines a static `dsb::HostAdapterRegistrar<Adapter>` in an anonymous namespace; you
may write that object yourself instead. The adapter must be default-constructible. Pass the file
(and its helpers) as `ADAPTER` to `dsb_add_storybook`:

```cmake
dsb_add_storybook(demo_storybook
    STORIES stories/Button.stories.cpp ...
    ADAPTER DemoAdapter.cpp DemoFonts.cpp DemoFonts.h DemoModes.cpp DemoModes.h
    LINK demo_ui DearStorybook::assets
    CONFIG "${PROJECT_SOURCE_DIR}/dearstorybook.json")
```

The first registration wins; a second adapter in the same storybook is ignored. Without any
registration, stories are drawn with the default adapter (`dsb::harness::DefaultHostAdapter`):
the themes listed above, densities that scale paddings and spacing by 0.75, 1.0 and 1.25, the
scale applied to every size and the font size, and Inter 14 px with the Lucide icons merged in.

## The demo's adapter

The demo library has its own theme (`demo::ui::Theme`), built from options: a colour scheme, an
accent, a density, a scale and reduced motion. Components read it with `CurrentTheme()`. The
adapter's job is to build that theme from a mode.

`examples/demo/storybook/DemoAdapter.cpp`:

```cpp
class DemoAdapter final : public dsb::HostAdapter {
 public:
  void ApplyMode(const dsb::Mode& mode) override {
    ui::Theme theme = ui::MakeTheme(ThemeOptionsFor(mode));
    theme.fonts = FindDemoFonts(*ImGui::GetIO().Fonts);
    ui::SetTheme(theme);
    // A fresh style each time: the mode can change on a context that is already styled.
    ImGuiStyle style;
    ui::ApplyImGuiStyle(theme, style);
    ImGui::GetStyle() = style;
  }

  // Dear ImGui rasterizes glyphs at the size they are drawn at, so the scale needs no handling.
  void LoadFonts(float /*scale*/) override {
    ImFontAtlas& atlas = *ImGui::GetIO().Fonts;
    if (FindDemoFonts(atlas).regular == nullptr) {
      AddDemoFonts(atlas);
    }
  }

  [[nodiscard]] dsb::ModeSpace Modes() const override { return DemoModeSpace(); }
};

DSB_REGISTER_HOST_ADAPTER(demo::storybook::DemoAdapter)
```

`examples/demo/storybook/DemoModes.cpp` maps names to the library's enums and declares the mode
space:

```cpp
constexpr std::array<Named<ui::ColorScheme>, 3> kSchemes{{
    {.name = "dark", .value = ui::ColorScheme::Dark},
    {.name = "light", .value = ui::ColorScheme::Light},
    {.name = "high-contrast", .value = ui::ColorScheme::HighContrast},
}};

constexpr std::array<Named<ui::Accent>, 4> kAccents{{
    {.name = "default", .value = ui::Accent::Mono},
    {.name = "blue", .value = ui::Accent::Blue},
    {.name = "teal", .value = ui::Accent::Teal},
    {.name = "violet", .value = ui::Accent::Violet},
}};

// kDensities: compact, normal, spacious

dsb::ModeSpace DemoModeSpace() {
  dsb::ModeSpace space;
  space.themes = Names(kSchemes);
  space.accents = Names(kAccents);
  space.densities = Names(kDensities);
  space.locales = {"en"};
  return space;
}

ui::ThemeOptions ThemeOptionsFor(const dsb::Mode& mode) {
  constexpr float kPercent = 100.0F;
  return {.scheme = Lookup(kSchemes, mode.theme, ui::ColorScheme::Dark),
          .accent = Lookup(kAccents, mode.accent, ui::Accent::Mono),
          .density = Lookup(kDensities, mode.density, ui::Density::Normal),
          .scale = static_cast<float>(mode.scale_percent) / kPercent,
          .reducedMotion = mode.reduced_motion};
}
```

`DemoFonts.cpp` adds Inter Regular, Inter SemiBold and JetBrains Mono from the fonts
DearStorybook embeds (`DearStorybook::assets`, `include/dsb/assets/fonts.h`), each with the Lucide
icons merged.

## Writing your own adapter

1. Decide what each axis means for your library, and name its values. A mode string that leaves
   an axis out takes that axis's default: theme `dark`, accent `default`, density `normal` and
   locale `en` where your host offers them, otherwise the first name `Modes()` lists for the
   axis. A mode that names a value the host does not offer is rejected. Snapshot file names leave
   out the accent and the locale only when they are `default` and `en`, so other names appear in
   every file name (`day-normal-100-a.brand.png`); the demo calls its monochrome accent `default`
   for this reason. If your themes are not called `dark` and `light`, set `defaultModes` in
   `dearstorybook.json`: the built-in list names them.
2. Return those names from `Modes()`. Leave `scales`, `viewports` and `backgrounds` alone unless
   you want other picker suggestions or viewport presets; any scale from 25 to 400 is accepted
   regardless.
3. In `ApplyMode`, build your theme from the mode and start from a fresh `ImGuiStyle`: the mode
   can change on a context that is already styled. Apply the scale to sizes (the demo multiplies
   lengths by `theme.options.scale`; with stock widgets, `style.ScaleAllSizes`). Fonts scale
   through the style (`style.FontScaleMain`), not by loading bigger fonts.
4. In `LoadFonts`, add your fonts to the current atlas, once. Use font files that are part of your
   source tree; system fonts differ between machines and break snapshots (see
   [Determinism](determinism.md)).
5. Map unknown values to a fallback rather than failing. Parsed modes are validated against
   `Modes()` first, so this only matters for modes built in code.
6. Honour `mode.reduced_motion` if your components animate.

Stories then see the mode through `ctx.CurrentMode()`, and components read your theme exactly as
they do in the application.
