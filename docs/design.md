# DearStorybook design

This document describes DearStorybook 0.1.0 as built: what it is for, the decisions that shape
it, its modules, how a story becomes pixels, how it is tested, and what it does not do yet. It is
a condensed, current version of the implementation plan. Where the code departs from the plan,
this document follows the code.

Related pages:

- [Architecture](architecture.md): the CMake target graph, the dependency rules and the data flow
  of the three front ends.
- Decision records: [0001 software rasterizer](adr/0001-software-rasterizer.md),
  [0002 runtime field tree](adr/0002-runtime-field-tree.md),
  [0003 MCP supervisor](adr/0003-mcp-supervisor.md),
  [0004 story context isolation](adr/0004-story-context-isolation.md),
  [0005 incremental canvas raster](adr/0005-incremental-canvas-raster.md).
- User guides: [writing components](writing-components.md), [writing stories](writing-stories.md),
  [modes and the host adapter](modes-and-host-adapter.md), [visual testing](visual-testing.md),
  [command line](cli.md), [MCP server](mcp.md), [integration](integration.md),
  [determinism](determinism.md).

## 1. What DearStorybook is

DearStorybook is a component workbench for Dear ImGui, in the spirit of Storybook for web UIs.
An application keeps its UI components in its own library. Beside it, a developer writes
*stories*: named starting points for a component's props, in `*.stories.cpp` files. The CMake
function `dsb_add_storybook()` links the stories, the component library and DearStorybook into
one executable, the *storybook*. That one program offers:

- a command line to browse, render and test stories: `list`, `schema`, `docs`, `shot`, `test`;
- snapshot tests: every story in a set of modes (theme, accent, density, scale, viewport, ...),
  compared with PNG baselines committed to git;
- an MCP server, `mcp`, through which an AI agent explores, renders and tests components;
- a graphical workbench, `gui`: a story tree, a live canvas, editable props, docs and code.

The repository builds a demo storybook, `demo_storybook`, over a 15-component demo library in
`examples/demo/`. It is both the example and the end-to-end test.

## 2. Goals and non-goals

Goals:

- **Deterministic pixels.** The same story, args and mode give the same image on every run,
  without a GPU, a display or a window. Snapshots can then be compared exactly. The design aims
  at identical images across platforms and compilers; see [Known limitations](#8-known-limitations)
  for what has been verified.
- **One answer everywhere.** The CLI, the MCP server and the GUI call one facade,
  `dsb::services::WorkbenchService`, so a story looks and fails the same way in all three.
- **Little ceremony for story authors.** Props are plain aggregates with a `Describe` function.
  A story is a designated initializer. There is no code generator and no macro in story files.
- **Isolation.** Each story draws in its own ImGui context. Its theme, fonts, scale and IDs never
  reach the workbench or another story, and a failed `IM_ASSERT` ends a frame, not the process
  (with the bundled ImGui).
- **Useful to an AI agent.** Machine-readable output (`--json`, JSON Schema, MCP structured
  content), errors that name the nearest valid value, and images the agent can look at.
- **A normal CMake package.** `find_package(DearStorybook)` or `add_subdirectory`/FetchContent,
  then one `dsb_add_storybook()` call.

Non-goals:

- DearStorybook is not a UI framework or a component library. The demo library is an example.
- Story pixels never come from a GPU. In the GUI, OpenGL only displays the software-rendered
  image and draws the workbench around it.
- No hot reload inside a running process. A code change needs a rebuild; the MCP supervisor can
  run the build and restart the server (see [ADR 0003](adr/0003-mcp-supervisor.md)).
- No scripting language. Components, stories, adapters and play scripts are C++.
- `dsb_mcp` is generic, but it is not meant as a general-purpose MCP SDK.

## 3. Key decisions

| # | Decision | Reason | Rejected |
|---|---|---|---|
| D1 | Stories are rasterized by an in-repo CPU renderer for `ImDrawData` (`dsb_render`), with integer coverage, sampling and blending. | Same pixels with no GPU, driver or display; works in CI and over MCP. | llvmpipe or SwiftShader; GPU readback. [ADR 0001](adr/0001-software-rasterizer.md) |
| D2 | Every story runs in its own `ImGuiContext` (`StorySession`). The GUI canvas shows the software-rendered image of that context as a texture and forwards input to it. | Theme, fonts, scale and IDs stay separate from the workbench; the canvas uses the snapshot renderer. | Drawing stories inside the workbench context; a GPU framebuffer per story. [ADR 0004](adr/0004-story-context-isolation.md) |
| D3 | One template: `Describe(props, v)` runs with a single `Reflector` and yields a runtime `FieldTree` with pointers into the props. Controls, JSON, schema, snippets and docs are plain `.cpp` code over that tree. | Small template footprint per story file; testable runtime code. | A templated visitor per output. [ADR 0002](adr/0002-runtime-field-tree.md) |
| D4 | `dsb::Component<Props>` stays an aggregate and registers itself through its last member, `detail::Registration<Props> registration{*this}`. The registry is a function-local static. | Designated initializers keep working; no macro in story files. | Macros; a constructor, which breaks designated initializers. |
| D5 | The bundled ImGui is built with `IMGUI_USER_CONFIG="dsb_imconfig.h"`: portable `sin`, `cos`, `acos`, `atan2`, `pow` and `log`, an exact `ImRsqrt`, and a replaceable `IM_ASSERT` handler. ImGui, the image, rasterizer and harness libraries, the GUI library and story code compile with `-ffp-contract=off -fno-fast-math` (`/fp:precise` on MSVC). Fonts are embedded and every render uses a fresh context. | libm and SSE approximations differ between platforms; fused multiply-add changes results. | Relying on diff tolerance alone. See [determinism](determinism.md). |
| D6 | nlohmann/json for JSON; an in-repo `Expected<T>`; exceptions only inside a module. | `std::expected` is C++23; one more dependency for about 100 lines was not worth it. | glaze (C++23), `tl::expected`. |
| D7 | An own, thin MCP implementation: newline-delimited JSON-RPC 2.0 on stdio, speaking the stateless 2026-07-28 revision and the legacy handshake (2025-11-25, 2025-06-18). The generic server (`dsb_mcp`) is separate from the storybook's tools (`dsb_mcp_tools`). | No mature, light C++ MCP SDK; clients in use span both eras. | A third-party SDK; one era only. |
| D8 | `mcp` runs as a supervisor that proxies to a worker process of the same program. It serves `reload` and `get_logs` itself. | A crashing story kills only the worker; a rebuilt program replaces the worker without the client reconnecting. | Shared-library reload; self-`exec`. [ADR 0003](adr/0003-mcp-supervisor.md) |
| D9 | The GUI is split into `dsb_app_ui` (ImGui only, platform-free) and `dsb_app_platform` (SDL3 window, OpenGL 3.2 context, ImGui backends). | The whole workbench renders headlessly through the same rasterizer, so every panel has golden-image tests. | Panels coupled to SDL. |
| D10 | Fonts are vendored binaries in `assets/fonts/` (Inter 4.1, JetBrains Mono 2.304, Lucide 1.88.0), embedded by `dsb_embed_binary()`. | Fonts are part of the snapshot contract and must be pinned bytes. | Download at configure time; system fonts. |
| D11 | Baselines are plain PNG files in git, marked binary in `.gitattributes`. | Content-fitted images are small; no extra tooling. | git LFS (still possible later). |
| D12 | Viewport `auto` crops the image to the visible story windows (popups and tooltips included) plus padding. A fixed viewport gives exactly `W x H` logical pixels times the scale. Scale enlarges content, not the canvas. | Small baselines that show only the component. | Always a full-screen capture. |
| D13 | `WorkbenchService` is the one facade with the logic. Front ends parse, call one method, and present the result. | The same question gets the same answer in CLI, MCP and GUI. | Logic in each front end. |
| D14 | A session redraws a changed frame only inside the rectangle where its triangles differ from the captured frame's (`PrimitiveLog`, `SoftwareRenderer::RenderWithin`), and the canvas texture uploads only that rectangle (`StorySession::CaptureDamage`). | Hover and animations re-rasterized and uploaded the whole canvas: 10–17 ms per frame at density 2 in Debug; a test holds that the pixels equal a whole rasterization. | A GPU path for the GUI canvas (its pixels would differ from the tests'); an image diff after a whole raster; a raster thread. [ADR 0005](adr/0005-incremental-canvas-raster.md) |

Notes on how the code realizes some of these:

- **D4.** `Component` also records its declaration site in a `std::source_location source`
  member. `save_story` appends new stories to that file as `dsb::ExtraStories<Props>` objects, so
  saving never rewrites the component's own declaration. The host adapter is registered with
  `DSB_REGISTER_HOST_ADAPTER(Type)` or a static `dsb::HostAdapterRegistrar<Type>`. That one macro
  lives in the adapter's file, not in story files. The first registered adapter wins; later ones
  are kept as conflicts so tools can report them.
- **D5.** With `DSB_IMGUI_TARGET` a consumer supplies their own ImGui (1.92 or newer, docking
  branch). Determinism is then per platform only, a failed `IM_ASSERT` ends the process, and the
  GUI and the install rules are refused at configure time.
- **D7.** Beyond tools, resources and prompts, the server offers the skills extension
  `io.modelcontextprotocol/skills` (`skills/list`, files at `skill://<name>/...` through
  `resources/read`) for filesystem clients such as [mcpfs](https://github.com/openai/mcpfs), and
  every story's picture as a listed resource `dsb://stories/{id}/image.png`. Tools a server cannot
  serve are not listed at all: the write tools without `--allow-write`, `open_in_gui` without a
  GUI build, `reload` without the supervisor. See [mcp.md](mcp.md).
- **D9.** `dsb_app_platform` does not depend on `dsb_app_ui`. It runs any
  `app_platform::PlatformClient`. The CLI's `gui` command joins the two: it wraps an
  `app_ui::Workbench` in a client and calls `RunPlatformApp`. Which launcher is linked is decided
  at build time (`gui_launcher_window.cpp` with `DSB_BUILD_GUI`, `gui_launcher_none.cpp`
  without), so no registrar or whole-archive linking is needed.

## 4. Modules

Each module is a static library built by `dsb_add_library()` (`cmake/DsbLibrary.cmake`), with its
public headers under `include/dsb/<module>/` and its sources under `src/<module>/`. The alias is
`DearStorybook::<name without dsb_>`, for example `DearStorybook::services`. The dependency graph
is in [architecture.md](architecture.md#2-target-graph).

| Module | Role |
|---|---|
| `dsb_base` | `Error` and `Expected`, logging (stderr by default, replaceable sink), slugs and story IDs, glob matching, UTF-8, Base64, SHA-256, JSON helpers, atomic file I/O, deterministic random numbers, type names, nearest-name suggestions, child processes. No ImGui. |
| `dsb_describe` | The `Describe` contract: `FieldBuilder`, `Reflector`, `FieldTree`. Derived from the tree: JSON args (`ToJson`, `ApplyJson`), JSON Schema, C++ snippets, the code of saved stories, docs table rows. No ImGui. |
| `dsb_core` | The story model: `Component`, `Story`, `ExtraStories`, `ArgsInstance`, `Registry`; modes (`Mode`, `ModeSpace`, `ParseMode`, `FormatMode`, `ModeId`, mode matrices); `Ctx` and `ForcedState`; `HostAdapter`; `Budget`, `Decorators`, `SnapshotOptions`; the `Play` interface. No ImGui. |
| `dsb_image` | `Image` (RGBA8, straight alpha), crop, downscale, blit, unpremultiply, PNG through stb, and a perceptual diff after pixelmatch with anti-aliasing detection. No ImGui. |
| `dsb_assets` | The embedded fonts and the Lucide icon names. No ImGui. |
| `dsb_imgui` | Dear ImGui 1.93.1 (docking) from pinned sources, with `dsb_imgui_config` (the user config, portable math, the assert hook). |
| `dsb_render` | `SoftwareRenderer`: an ImGui renderer backend that draws `ImDrawData` into an `Image`. |
| `dsb_harness` | `StorySession` (one story, live, in its own context), `RenderStory` (one-shot render), `DefaultHostAdapter`, log and action capture, forced states, captioned contact sheets. |
| `dsb_controls` | `DrawControls`: the props editors, drawn with ImGui from a `FieldTree`. |
| `dsb_snapshot` | `SnapshotStore`, `TestRunner` with smoke and snapshot checks, JUnit XML and a self-contained HTML report. |
| `dsb_services` | `ProjectConfig` (`dearstorybook.json`), `WorkbenchService`, the DTOs and their JSON, component docs as Markdown, conventions text, `LogStore`, the build runner and compiler diagnostic parser. |
| `dsb_mcp` | A generic MCP server: JSON-RPC messages, stdio and in-memory transports, both protocol eras, tools, resources, prompts, skills, and the `Supervisor`. Depends on `dsb_base` only. |
| `dsb_mcp_tools` | The storybook's MCP tools, resources, prompts and skill. Each tool reads its arguments, calls one service method and shapes the result. |
| `dsb_app_ui` | The workbench GUI without a platform: theme tokens, widgets, panels (sidebar, canvas, controls, actions, logs, docs, code), command palette, story host, canvas texture, Markdown view (md4c), settings, deep links, headless workbench screenshots. |
| `dsb_app_platform` | The native shell: SDL3 window, OpenGL 3.2 core context, ImGui's SDL3 and OpenGL 3 backends, an idle-throttled main loop. Built with `DSB_BUILD_GUI` only. |
| `dsb_cli` | The command line (CLI11) and `dsb::Main`. |

Three targets assemble a storybook: `DearStorybook::dsb` (interface: what a story file compiles
against, `dsb_core` plus ImGui), `dsb_main` (object library with `main()`), and
`DearStorybook::workbench` (interface: `dsb_cli` plus `main()`).

## 5. From registration to pixels

This is the path of one story through `shot`, `test`, MCP `render` or the GUI canvas.

1. **Declaration.** A story file defines a static object:

   ```cpp
   static dsb::Component<StatusBadgeProps> kStatusBadge{
       .title = "Display/Status badge",
       .stories = {{.name = "Default"}, {.name = "Warning", .args = ...}},
   };
   ```

   The props type has a `Describe` function found by argument-dependent lookup; the component
   library writes it as a template over the visitor and needs no DearStorybook header (see
   [writing components](writing-components.md) and [writing stories](writing-stories.md)).
2. **Registration.** During static initialization the `registration` member calls
   `detail::MakeComponentEntry`. It copies the render function, decorators and stories into a
   shared `ComponentModel<Props>`, adds an implicit `Default` story when there are none, takes
   the snippet function name from `function` or derives it from the props type, and records the
   source file. `RegisterComponent` adds the entry to `Registry::Global()`. Story IDs are `<component-slug>--<story-slug>`, for
   example `display-status-badge--default`. Duplicate IDs become registration errors, and every
   command then exits with code 4. The story files form an OBJECT library, so the linker cannot
   drop the static objects.
3. **Start-up.** `main()` calls `dsb::Main`, which runs the CLI. It loads the project config
   (`--config`, else the path baked in by `dsb_add_storybook`, else the first
   `dearstorybook.json` found upwards from the working directory), creates the registered host
   adapter (or uses `DefaultHostAdapter`), and constructs one `WorkbenchService`.
4. **Request.** A front end calls the service, for example `Render(params)`. The service finds
   the story (an unknown ID fails with `kNotFound` and the nearest ID), parses the mode against
   the host adapter's `ModeSpace`, checks the background zone and forced states, and builds a
   `harness::SessionConfig`.
5. **Session.** `harness::RenderStory` creates a `StorySession`. The story's `ArgsInstance` starts
   from `Props{}`, runs the story's `args` function, then applies the JSON overrides through
   `describe::ApplyJson` (view fields such as `std::string_view` get storage in `ArgBuffers`). A
   new `ImGuiContext` with its own font atlas is made current for setup only. The host adapter's
   `LoadFonts` and `ApplyMode` run in it, then the `SoftwareRenderer` is attached as its backend.
6. **Frames.** The session runs warm-up frames: 3 by default, 3 more when hover or press is
   forced. The third frame from the end uses a 10 s time step, so animations reach their end
   state and delayed tooltips open. Each frame re-applies the mode if another context used the
   adapter in between, calls `HostAdapter::BeginFrame`, and draws the story's render function
   (the story's own, else the component's) with the live props and a `Ctx` inside a borderless
   story window. Forced states are applied to the target item. Stacks the story leaves unbalanced
   are repaired and logged. A failed `IM_ASSERT` throws out of ImGui, is caught, and fails the
   frame; the context is discarded.
7. **Capture.** The capture region is the union of the visible windows plus padding (viewport
   `auto`) or the whole viewport (fixed). The software renderer rasterizes the last frame's
   `ImDrawData` into an `Image` over the background zone's colour. A `transparent` background is
   unpremultiplied before encoding.
8. **Result.** `RenderStory` returns the image, metrics (vertices, draw commands, median render
   time, warnings, skipped callbacks), logs, actions and the effective args. Then each consumer
   continues:
   - `shot` writes the PNG, and optionally the metrics as JSON;
   - `test` compares with `<snapshotDir>/<story-id>/<mode-id>.png`, for example
     `display-status-badge--default/dark-normal-100.png`, and on failure leaves
     `<mode-id>.actual.png` and `<mode-id>.diff.png` under `<outputDir>/<story-id>/`;
   - `diff` compares the same way and returns a captioned sheet of baseline, actual and diff;
   - the MCP tools ask the service to scale the image down to fit `maxImageSize`, by default the
     config's `mcp.imageMaxSide` (1024), and return it as a base64 PNG block next to the
     structured result;
   - the GUI keeps the session open instead, steps it once per frame with the canvas input, and
     uploads each capture into a texture of the workbench's context
     ([ADR 0004](adr/0004-story-context-isolation.md)).

## 6. Front ends

- **CLI** ([cli.md](cli.md)): `list`, `schema`, `docs`, `shot`, `test`, `mcp`, `gui`, and the
  hidden `screenshot-ui`. Results go to stdout (tables, or JSON with `--json`), diagnostics to
  stderr. Exit codes: 0 success, 1 test failures, 2 usage error, 3 runtime or configuration
  error, 4 registration errors, 5 feature not in this build (`gui` without the GUI). A build with
  the GUI opens the workbench when no command is given; a headless build requires a command.
- **MCP** ([mcp.md](mcp.md)): `mcp [--allow-write] [--no-supervisor]` over stdio. Tools:
  `list_components`, `list_stories`, `get_story`, `render`, `render_matrix`, `run_tests`, `diff`,
  `get_logs`, and where available `reload`, `open_in_gui`, `accept_baseline`, `save_story`.
  Resources: `dsb://conventions`, `dsb://components/{id}`, `dsb://schema/{id}`,
  `dsb://stories/{id}/image.png`. Prompts: `new_component`, `review_component`,
  `describe_visual_change`. One skill named after the storybook's program.
- **GUI**: `gui [--story ID] [--mode M] [--args JSON|@file]` opens the workbench window. Settings
  (`settings.json`, `layout.ini`) live in the per-user configuration directory, for example
  `~/.config/dearstorybook/<program>` on Linux.

## 7. Testing strategy

All tests run locally through CTest; there is no hosted CI. The test presets
(`ctest --preset dev-headless`, `dev`, ...) run 2 jobs in parallel and leave out the `install`
label.

- **Unit tests.** One GoogleTest executable per module (`dsb_base_tests` ... `dsb_app_ui_tests`),
  created by `dsb_add_test()`, which discovers test cases at test time. White-box tests reach
  private headers through `<module>_internals` interface targets.
- **Golden files.** Expected text, JSON and PNG output lives in `tests/golden/`. PNG goldens are
  compared pixel for pixel: rasterizer frames, harness compositions, controls, and every
  workbench panel in both themes, rendered headlessly through the software renderer.
  `DSB_UPDATE_GOLDEN=1` rewrites them; actual images go to `build/<preset>/golden-actual/`.
  New or changed golden images are looked at before they are committed.
- **Determinism tests.** The same frame in two fresh contexts is byte-identical; `RenderStory`
  gives the same image twice and after a different story; the portable math matches libm within
  a few ulp and its bit patterns are pinned.
- **Integration.** `demo_integration_tests` checks the demo registry (IDs, docs, story counts),
  round-trips every story's args through JSON, and runs MCP end to end in process.
- **Snapshots.** `dsb_add_storybook` registers `demo_storybook.smoke` and
  `demo_storybook.snapshots` (label `snapshot`): every demo story against its committed baselines,
  in the seven default modes of the repository's `dearstorybook.json` (the phone-viewport story has
  two modes of its own).
- **Command line.** `tests/cli/RunCli.cmake` runs the real `demo_storybook` (label `cli`): output
  against goldens, exit codes, PNGs equal to baselines, reports written on failure. The GUI cases
  run on SDL's offscreen video driver and skip where no GUI is built.
- **MCP over stdio.** `tests/mcp/mcp_stdio_test.py` (Python standard library only, test
  `Mcp.stdio`) drives the real binary: both protocol eras, stdout carrying protocol lines only,
  the supervisor with a succeeding and a failing `reload`, the in-process mode, skill files and
  story image resources.
- **Platform shell.** `dsb_app_platform_ui_tests` runs SDL3 and OpenGL on the offscreen driver and
  reads textures back with `glGetTexImage`; it skips where no offscreen OpenGL context exists.
- **Build helpers and layering.** `dsb_cmake_tests` and the `DsbStorybook.*` tests check
  `dsb_embed_binary()` and `dsb_add_storybook()`. `Layering.DemoUiHasNoDearStorybookIncludes`
  scans the demo library for `dsb/` includes, and a second test proves the scan reports a
  violation.
- **Package.** `install_consumer` (label `install`, `ctest --preset install`) installs into a fresh
  prefix and builds and runs `examples/consumer` against it.
- **Static checks.** Presets `asan` (AddressSanitizer and UBSan), `coverage` (gcov, `coverage`
  target with gcovr) and `tidy` (clang-tidy on every DearStorybook source). The `lint` target
  runs `format-check` and `check-file-length` (300 lines per source file).

Baselines are updated with `<storybook> test --update-baselines` or the
`<storybook>_update_baselines` target, then reviewed as images before they are committed. The
workflow is in [visual-testing.md](visual-testing.md).

## 8. Known limitations

- **Cross-platform identity is designed, not proven.** Everything has been built and tested on
  Linux with GCC 13 only. The presets for Clang, MSVC and macOS exist, but no build with them is
  known to have run. The Windows process code (`src/base/process_win32.cpp`) follows the
  documented API but has not been compiled.
- **No CI.** The planned GitHub Actions workflow does not exist. The layering, format and
  file-length checks run as local CTest tests and build targets.
- **The web build is the workbench only.** The page has no command line, no MCP server and no
  project files: it cannot run the tests, write baselines or append a saved story to its file,
  and keeps its settings in the browser's `localStorage`. It has been checked in headless
  Chromium only. See [web.md](web.md).
- **No licence file.** The licence is an open question.
- **`reload` on Windows.** A running executable cannot be overwritten there, so the link step of a
  rebuild fails while the supervisor and its worker run. The plan's shadow-copy launcher is not
  implemented.
- **Crashes outside MCP.** A failed `IM_ASSERT` (with the bundled ImGui) and an exception are
  caught per frame. A segmentation fault or `abort()` in story code still ends `test`, `shot` and
  the GUI; only the supervised MCP server survives it.
- **Play scripts and budgets are not executed.** Stories can declare `play` functions and
  `Budget` limits. Both are stored and reported (`list` shows a PLAY column, `get_story` returns
  the budget), but no test runs them.
- **Software rendering limits.** ImGui user draw callbacks cannot run in software; they are
  skipped and counted in the metrics. Textures the renderer has not seen (for example a raw
  OpenGL texture ID passed to `ImGui::Image`) draw nothing and are counted. The GUI renders the
  canvas at most 4 image pixels per canvas pixel and within 8 million pixels; beyond that it
  magnifies.
- **No custom field types.** The plan's `FieldTraits<T>` extension point for custom value types
  (money, dates, own colour types) does not exist. Props fields must use the built-in kinds
  listed in [writing components](writing-components.md).
- **One thread.** Story sessions, ImGui and the assert hook belong to one thread. Tests run
  serially within one process.
- **Not implemented from the plan's later phases:** the matrix and changes tabs in the GUI,
  interaction testing with the Dear ImGui Test Engine, generated edge-case stories,
  accessibility checks, the GUI-attached MCP mode, and parallel test shards.
