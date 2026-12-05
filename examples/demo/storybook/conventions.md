## demo::ui

The demo component library lives in `examples/demo/ui`, in namespace `demo::ui`. It depends on
Dear ImGui alone: never include a `dsb/` header there. It would not compile, and the
`Layering.*` tests check it too. Stories live in `examples/demo/storybook/stories`, one `<Component>.stories.cpp` per
component.

### Components

- One public header per component in `include/demo/ui/`, one source in `src/`. The header
  holds the props, the result, the component function and `Describe`.
- Props members are camelCase (`fullWidth`, `maxWidth`) and enumerators plain names
  (`Tone::Warning`): both appear in JSON args, the controls panel and generated code.
- Take every colour and size from `CurrentTheme()`: colours by role from `theme.colors`
  (`ForTone(tone)` for semantic colours), sizes from `theme.metrics` (`ForSize(size)` for
  controls). Never write a colour or pixel value in a component.
- Lengths in props are logical pixels; multiply them by `theme.options.scale`. Font sizes
  stay unscaled: Dear ImGui scales fonts itself.
- Draw custom shapes through the helpers in `src/Draw.h`, which apply the style alpha, so a
  component dims inside `ImGui::BeginDisabled` like the stock widgets.
- Interactive components submit one item (`ImGui::InvisibleButton` with
  `ImGuiButtonFlags_EnableNav`), so they take keyboard focus and show the theme's focus ring.
- Text that may not fit ends in an ellipsis (`FitText`) and shows in full in a tooltip.
- Colour never carries meaning alone: a toned component also says it in words or with an
  icon.

### Theme

- Three schemes (dark, light, high contrast), four accents (mono, the default, then blue, teal
  and violet) and three densities. A new colour gets a role in `Palette`, a value in every scheme in
  `src/Schemes.cpp`, and a contrast test in `tests/unit/demo/theme_palette_test.cpp`.
- Text reaches 4.5:1 against the backgrounds it is used on; indicators, outlines in high
  contrast and focus rings reach 3:1.
- Neutrals are greys without a tint. Primary actions, selection and focus take the accent,
  which is monochrome by default; hue is left to the tones, which carry status. Never mark a
  state with a coloured strip or bar: an active tab or a selected row gets a neutral fill, a
  heavier font, or at most a neutral underline.

### Stories

- The first story shows the props' defaults and sets no args. Call it `Default`, or after the
  state the defaults show ("Unchecked", "Off", "Empty"). Then one story per variant and per
  state, named after it ("Secondary", "Loading", "Disabled").
- One overview story with a custom render shows every variant ("All variants", "All tones").
  Loop with `dsb::EnumValues<E>()`, give each item `dsb::Id(value)`, and copy the props before
  changing them.
- Map the workbench's forced `loading` and `error` states onto the matching props in the
  component's render function.
- Report what a user does with `ctx.Action("clicked", ...)`.
- Controlled components (checkbox, switch, inputs) return the new value in their result; the
  render function writes it back into the live props, so the canvas and the controls agree.
- Every story is tested in the default modes of `dearstorybook.json`: dark, light,
  high-contrast, dark compact, dark spacious, and dark at 150 % and 200 %. Review new baselines
  as images before committing them (`cmake --build --preset dev-headless --target
  demo_storybook_update_baselines`).
