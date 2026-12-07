# Modes

A mode is what a story is drawn in: theme, accent, density, locale, scale, viewport and reduced motion. The tools take it as comma-separated tokens in any order, ignoring case, such as `light,compact,150`. An axis left out keeps its default; theme, density and scale default to `dark`, `normal` and `100`.

| Axis | Values in dearstorybook | Tokens |
|---|---|---|
| theme | `dark`, `light` | the name, or `theme=<name>` |
| accent | `default`, `violet`, `teal`, `amber`, `rose` | the name, or `accent=<name>` |
| density | `compact`, `normal`, `spacious` | the name, or `density=<name>` |
| locale | `en` | the name, or `locale=<name>` |
| scale | `100`, `125`, `150`, `200`; any percent from 25 to 400 | `150` or `150%` |
| viewport | `phone` (390x844), `tablet` (820x1180), `laptop` (1366x768), `desktop` (1920x1080); any size; `auto` fits the content | the preset, `800x600` or `auto` |
| reduced motion | off unless asked for | `reduced-motion` or `motion` |

A bare name is looked up among the themes, densities, accents and locales; when two axes share it, name the axis. render's `background` argument takes `surface`, `sunken`, `frame`, `transparent`.

## Matrices

render_matrix and run_tests take mode matrix expressions. Within one expression, tokens of the same axis are alternatives and different axes combine, so `dark,light,100,150` is four modes and `light,compact,125` is one. Expressions given as separate entries, or separated by `;`, are united. render_matrix's `themes`, `scales` and other list arguments add their values to every expression, or to the default mode when `modes` is left out. One matrix holds at most 256 modes.
