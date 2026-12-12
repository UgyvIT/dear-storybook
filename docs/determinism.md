# Determinism

Snapshot tests are only useful when the same story always produces the same image. DearStorybook
is built so that it does: given the same story, args, mode and DearStorybook build, every
render produces the same pixels, and baselines compare with a tolerance of zero. This page says
exactly what is guaranteed, what is designed but not yet verified, and what your stories must do
to keep their part.

The reasoning behind the design is in [ADR 0001](adr/0001-software-rasterizer.md) (the software
rasterizer) and [ADR 0004](adr/0004-story-context-isolation.md) (one Dear ImGui context per
story).

## Summary

| Statement | Status |
| --- | --- |
| The same storybook executable renders a story identically on every run, in any order, alone or in a full test run. | Guaranteed and tested. |
| No GPU, graphics driver, display, window system, system font or screen DPI affects a snapshot. | Guaranteed by construction: none of them is used. |
| The committed baselines match on any Linux x86-64 machine with the same compiler. | Verified with GCC 13.3, Debug build. |
| Other compilers, optimization levels, operating systems and CPU architectures produce the same pixels. | Designed for, not verified. There is no CI yet. |
| A storybook built with your own Dear ImGui (`DSB_IMGUI_TARGET`) is reproducible across platforms. | Not guaranteed: only on one platform and toolchain. |
| `metrics.renderTimeUs` is reproducible. | No: it is a time measurement. |

## What makes rendering deterministic

### A software rasterizer

Snapshots never touch a GPU. Dear ImGui produces its draw lists as usual, and a software renderer
(`include/dsb/render/software_renderer.h`) turns them into pixels with integer arithmetic only:

- vertex positions are converted to 24.8 fixed point, and triangles are rasterized with 64-bit
  integer edge functions, sampling at pixel centres with a top-left fill rule, so shared edges
  are drawn exactly once;
- colours and texture coordinates are interpolated with plane equations; axis-aligned rectangles
  take a fast path that is tested to produce the same pixels as the triangle path;
- textures are sampled bilinearly with 8-bit weights, clamped to the edge;
- blending is integer arithmetic that matches Dear ImGui's OpenGL 3 backend
  (`SRC_ALPHA, ONE_MINUS_SRC_ALPHA` for colour, `ONE, ONE_MINUS_SRC_ALPHA` for alpha).

The `transparent` background zone keeps the alpha channel; the PNG is unpremultiplied before it
is encoded.

### Dear ImGui with portable math

DearStorybook builds Dear ImGui with its own configuration, `dsb_imconfig.h`
(`DSB_DETERMINISTIC_IMGUI`, on by default). Every translation unit that includes `imgui.h`,
including your component library, sees it:

- `ImCos`, `ImSin`, `ImAcos`, `ImAtan2`, `ImPow` and `ImLog` (used for rounded corners, circles
  and arcs) use DearStorybook's own implementations, which give bit-identical results on every
  platform, at `-O0`, `-O2` and `-O3 -march=native`, and stay within 3 ulp of glibc.
- `ImRsqrt` is an exact division instead of the SSE approximation, whose result differs between
  CPU vendors. Exact IEEE operations (`fabs`, `sqrt`, `fmod`, `ceil`) still use the C library.
- `IM_ASSERT` goes to a replaceable handler. The test harness turns a failed assertion into an
  error for that story instead of ending the process.
- `IMGUI_DISABLE_OBSOLETE_FUNCTIONS` is defined, so your components cannot use Dear ImGui's
  obsolete API.

### Strict floating point

Dear ImGui, the renderer, the harness and every storybook's story files are compiled with strict
IEEE floating point: `-ffp-contract=off -fno-fast-math` with GCC and Clang, `/fp:precise` with
MSVC, and SSE2 math (no x87) on 32-bit x86. Fused multiply-add contraction is the most common
reason why the same source computes different floats on different compilers and CPUs.

Your component library computes the geometry that ends up in the snapshots, so compile it the
same way:

```cmake
dsb_target_deterministic_fp(my_components)
```

The demo does this for `demo_ui`. `examples/consumer` does not, to stay minimal.

### Pinned fonts

Fonts are rasterized by Dear ImGui's bundled stb_truetype from font files compiled into the
program, never from system fonts. DearStorybook embeds Inter 4.1 (Regular and SemiBold),
JetBrains Mono 2.304 and the Lucide 1.88.0 icons; `assets/fonts/README.md` lists their sources
and SHA-256 hashes, and a unit test pins each file's size and hash. Your host adapter should do
the same with your own fonts: load them from files in your repository or embed them.

### A fresh context for every render

`shot`, `test`, `render` and the other MCP tools draw every story in a new Dear ImGui context
with a new font atlas, so nothing leaks from one story into the next:

- `io.IniFilename` and `io.LogFilename` are null: no `imgui.ini` is read or written;
- the text cursor does not blink, no software cursor is drawn, and the mouse starts outside the
  canvas;
- keyboard navigation is enabled, so focus states can be forced;
- a link (`ImGui::TextLinkOpenURL`) opens nothing, on the workbench's canvas too: Dear ImGui's
  default handler would start a program (`xdg-open`, `open`) in the middle of a test run;
- each story has a private clipboard, on the workbench's canvas too: Dear ImGui's default on
  Windows is the system's, through which a story would paste what another story, or another
  program, left there. The live canvas passes a story's copy or cut on to the system only when
  the user asked for it (see ADR 0004); headless runs never touch the system's clipboard;
- Dear ImGui's error recovery is on, with its tooltips, debug log and assertions off. A usage
  error it recovers from (such as a missing `End()`) becomes a warning in the story's log, which
  fails the smoke test.

### Time, frames and randomness

- Every frame advances by exactly 1/60 s, whatever the wall clock does.
- A story is run for 3 frames before it is captured (a little more with forced states). An
  auto-sized window needs its first frame to measure itself.
- The third frame from the end uses a time step of 10 s, but never the first frame: an
  animation a story starts there, timed on `ImGui::GetTime()`, settles too. Time-based
  animations therefore reach their end state, and tooltips that wait for a hover delay open,
  before the capture.
- `ctx.Time()` advances by the same fixed steps; `ctx.Frame()` counts frames.
- `ctx.Rng()` is a SplitMix64 generator with portable distributions, seeded with the same value
  (`0x5EED`) every time a story starts. Unlike `std::*_distribution`, its output is the same with
  every standard library.

### Scale without DPI

The framebuffer scale is always 1. A mode's scale (`150` in `light,compact,150`) reaches the
components through the host adapter, which applies it to the style and the font size, exactly as
on a screen with that content scale. The screen's DPI never enters a snapshot. The workbench
window draws its canvas with the same software renderer, but at up to 4 image pixels per canvas
pixel, following its zoom and the screen's scale, so that the story stays sharp. That affects
only the window, never `shot`, `test` or MCP.

## What your stories must do

Determinism ends where a story reads something that changes. In story and component code:

- Take time from `ctx.Time()`, never from a clock. Take random numbers from `ctx.Rng()`, never
  from `rand()`, `std::random_device` or a time-seeded generator.
- Do not read files, environment variables, the locale or the network while drawing.
- Do not keep state in globals or function-local statics between renders. Each render starts
  from a fresh context and from the story's args; a static survives and makes the second render
  differ from the first.
- Do not iterate over unordered containers (`std::unordered_map`) to decide what to draw: their
  order differs between standard libraries.
- Do not draw with `ImDrawList::AddCallback`. User callbacks cannot run in a software renderer;
  they are skipped and counted in `metrics.skippedCallbacks`.
- Draw images only from textures Dear ImGui manages (the textures in `ImDrawData::Textures`, such
  as the font atlas). A raw backend texture, such as an OpenGL texture name passed to
  `ImGui::Image`, is unknown to the software renderer and draws nothing.
- Map `ctx.ReducedMotion()` to the end state of animations, and do not start animations that have
  no end state. A story that cannot be captured stably can skip its snapshots with
  `.snapshot = {.skip = true, .skip_reason = "..."}`.

## What is not guaranteed

- **Other toolchains and platforms.** Clang, MSVC, macOS, Windows and ARM have been designed for
  (portable math, strict floating point, integer rasterization) but never run against the
  committed baselines. Until a CI workflow exists, treat a mismatch on another platform as a
  possible DearStorybook bug and report it, rather than updating the baselines.
- **Release against Debug builds.** The deterministic math is tested to be bit-identical at
  `-O0`, `-O2` and `-O3 -march=native`. The whole pipeline at different optimization levels has
  not been compared against the baselines.
- **Your own Dear ImGui.** With `DSB_IMGUI_TARGET`, Dear ImGui's math and assertions are those of
  your build. Snapshots are then reproducible only on one platform and toolchain, and a failed
  `IM_ASSERT` ends the process.
- **Changes of inputs.** A different Dear ImGui version, font file, host adapter or theme
  changes pixels by design. Upgrade such inputs in their own commit, together with regenerated and
  reviewed baselines.
- **The workbench window.** The window's own interface is drawn with OpenGL, and its canvas
  keeps the story running interactively at a pixel density that follows the zoom. What it shows
  is meant for people and is not a snapshot; `shot`, `test` and MCP are.
- **Crashes.** A failed `IM_ASSERT` or a C++ exception fails one story. A segmentation fault or
  `abort()` in story code ends `test`, `shot` and the window; only the supervised MCP server
  survives it (see [MCP](mcp.md#processes-the-supervisor)).

## Tolerances are the second line of defence

The diff options (`threshold`, `ignoreAntialiasing`, `maxDiffRatio`, `maxDiffPixels`; see
[Visual testing](visual-testing.md#diffs-and-tolerances)) exist for the cases above that are not
guaranteed: a platform that rounds one glyph edge differently, or a component that draws
something you cannot pin down. The defaults allow no differing pixel. Keep them that way, and
when a story is flaky, find the input that changes rather than raising its tolerance.
