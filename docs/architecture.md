# Architecture

This page shows how DearStorybook's CMake targets are layered, which target may depend on which,
and how a request from each of the three front ends (CLI, MCP server, GUI) travels through the one
facade, `dsb::services::WorkbenchService`. The reasons behind the structure are in the
[design document](design.md) and the decision records under [adr/](adr/).

## 1. Layers

The DearStorybook modules are static libraries made by `dsb_add_library()`
(`cmake/DsbLibrary.cmake`), aliased `DearStorybook::<name without dsb_>`. The table also lists
the Dear ImGui targets the project compiles and the targets that assemble a storybook. A target
may depend only on targets in the rows above it.

| Layer | Targets | Direct dependencies |
|---|---|---|
| Foundation | `dsb_base` | nlohmann_json, Threads |
| Model and assets, no ImGui | `dsb_describe` | `dsb_base`, magic_enum |
| | `dsb_core` | `dsb_base`, `dsb_describe` |
| | `dsb_image` | `dsb_base`; stb (build only) |
| | `dsb_assets` | `dsb_base` (private) |
| Protocol, no ImGui | `dsb_mcp` | `dsb_base` |
| Dear ImGui | `dsb_imgui_config` | none |
| | `dsb_imgui` | `dsb_imgui_config` (with `DSB_DETERMINISTIC_IMGUI`) |
| | `dsb_imgui_backends` (GUI builds) | `dsb_imgui`; SDL3 (private) |
| Drawing | `dsb_render` | `dsb_image`, `dsb_imgui` |
| | `dsb_controls` | `dsb_describe`, `dsb_imgui` |
| Harness | `dsb_harness` | `dsb_core`, `dsb_image`, `dsb_imgui`, `dsb_render`; `dsb_assets`, `dsb_imgui_config` (private) |
| Tests over stories | `dsb_snapshot` | `dsb_core`, `dsb_harness`, `dsb_image` |
| Facade | `dsb_services` | `dsb_base`, `dsb_core`, `dsb_describe`, `dsb_harness`, `dsb_image`, `dsb_snapshot` |
| Front-end libraries | `dsb_mcp_tools` | `dsb_mcp`, `dsb_services` |
| | `dsb_app_ui` | `dsb_base`, `dsb_core`, `dsb_harness`, `dsb_image`, `dsb_imgui`, `dsb_services`; `dsb_assets`, `dsb_controls`, md4c objects (private) |
| | `dsb_app_platform` (GUI builds) | `dsb_base`, `dsb_imgui`; `dsb_imgui_backends`, SDL3 (private) |
| Command line | `dsb_cli` | `dsb_core`, `dsb_services`; `dsb_app_ui`, `dsb_mcp_tools`, `dsb_app_platform` (GUI builds), CLI11 (all private) |
| Assembly | `dsb_main` (OBJECT) | `dsb_cli` (private) |
| | `DearStorybook::workbench` (INTERFACE) | `dsb_cli`, the objects of `dsb_main` |
| | `DearStorybook::dsb` (INTERFACE) | `dsb_core`, `dsb_imgui` |

`dsb_add_storybook(<name> ...)` (`cmake/DsbStorybook.cmake`) adds two more targets per storybook:
`<name>_stories`, an OBJECT library of the story files and the host adapter that links
`DearStorybook::dsb` and the application's component libraries, and the executable `<name>`,
which links `<name>_stories` and `DearStorybook::workbench`.

## 2. Target graph

The graph shows the direct links of section 1 without the edges a longer path already implies;
`dsb_cli → dsb_services` stays because it is the CLI's public dependency. Solid arrows are public
links, dotted arrows private ones. Third-party targets are left out. `demo_storybook_stories`
stands for the `<name>_stories` library of any storybook.

```mermaid
flowchart TD
    subgraph storybook["Linked by every storybook executable"]
        workbench["DearStorybook::workbench<br/>INTERFACE"]
        main["dsb_main<br/>OBJECT"]
    end
    stories["demo_storybook_stories<br/>OBJECT, story files"]
    dsb["DearStorybook::dsb<br/>INTERFACE"]

    cli[dsb_cli]
    mcp_tools[dsb_mcp_tools]
    app_ui[dsb_app_ui]
    app_platform["dsb_app_platform<br/>GUI builds only"]
    services["dsb_services<br/>WorkbenchService"]
    snapshot[dsb_snapshot]
    harness[dsb_harness]
    controls[dsb_controls]
    render[dsb_render]
    mcp[dsb_mcp]
    core[dsb_core]
    describe[dsb_describe]
    image[dsb_image]
    assets[dsb_assets]
    base[dsb_base]
    imgui["dsb_imgui<br/>+ dsb_imgui_config"]
    backends["dsb_imgui_backends<br/>GUI builds only"]

    workbench --> cli
    workbench --> main
    main -.-> cli
    stories --> dsb
    dsb --> core
    dsb --> imgui

    cli --> services
    cli -.-> mcp_tools
    cli -.-> app_ui
    cli -.-> app_platform

    mcp_tools --> mcp
    mcp_tools --> services
    app_ui --> services
    app_ui -.-> controls
    app_ui -.-> assets
    app_platform --> base
    app_platform --> imgui
    app_platform -.-> backends
    backends --> imgui

    services --> snapshot
    snapshot --> harness
    harness --> core
    harness --> render
    harness -.-> assets
    render --> image
    render --> imgui
    controls --> describe
    controls --> imgui
    core --> describe
    describe --> base
    image --> base
    assets -.-> base
    mcp --> base
```

Third-party code and how it is linked:

| Dependency | Version | Used by | Link |
|---|---|---|---|
| Dear ImGui (docking) | 1.93.1 | `dsb_imgui`, `dsb_imgui_backends` | compiled from pinned sources by our own targets |
| nlohmann/json | 3.12.0 | `dsb_base` | public |
| magic_enum | 0.10.0 | `dsb_describe` | public |
| stb (`stb_image`, `stb_image_write`) | commit `6b5799b` | `dsb_image` | `$<BUILD_INTERFACE:dsb_stb>`, private |
| CLI11 | 2.7.2 | `dsb_cli` | `$<BUILD_INTERFACE:CLI11::CLI11>`, private |
| md4c | 0.5.2 | `dsb_app_ui` | `src/md4c.c` compiled as `dsb_md4c` objects into `dsb_app_ui` |
| SDL | 3.4.22 | `dsb_imgui_backends`, `dsb_app_platform` | private; video and events subsystems only |
| GoogleTest | 1.18.0 | tests | not installed |

All are fetched by `dsb_declare_dependency()` (`cmake/deps/DsbFetch.cmake`), pinned by URL and
SHA-256, and cached in `.deps/`. With `DSB_USE_SYSTEM_DEPS=ON`, installed packages are tried
first where the module allows it.

Supporting targets not in the graph:

- `dsb_config` (INTERFACE): C++20, the `include/` directory and the generated `dsb/version.h`.
  Every `dsb_add_library()` target links it publicly.
- `<module>_internals` (INTERFACE): a module's private headers, for white-box tests only. No
  library links them and they are not installed.
- `dsb_test_support`, `dsb_test_render_support`, `dsb_test_storybook`, `dsb_test_mcp_client`:
  shared test infrastructure under `tests/support/`.

## 3. Dependency rules

1. **Downward only.** A target depends only on the layers above it in section 1. There are no
   cycles.
2. **No ImGui in the model.** `dsb_base`, `dsb_describe`, `dsb_core`, `dsb_image`, `dsb_assets`
   and `dsb_mcp` do not link `dsb_imgui`. ImGui's include directory comes only from
   `dsb_imgui`, so an `#include <imgui.h>` in these modules does not compile.
3. **A generic protocol library.** `dsb_mcp` depends on `dsb_base` alone and knows nothing about
   stories. The storybook's tools live in `dsb_mcp_tools`.
4. **No logic in front ends.** `dsb_cli`, `dsb_mcp_tools` and `dsb_app_ui` parse input, call
   `WorkbenchService`, and present the result. `dsb_mcp_tools` and `dsb_app_ui` do not depend on
   each other or on `dsb_cli`.
5. **A platform shell without a story model.** `dsb_app_platform` links only `dsb_base`,
   `dsb_imgui`, the ImGui backends and SDL3. It runs any `app_platform::PlatformClient`. Only
   `dsb_cli` joins it with `dsb_app_ui`, in `src/cli/gui_launcher_window.cpp`. Without
   `DSB_BUILD_GUI`, the CLI links `gui_launcher_none.cpp` instead, and `gui` exits with code 5 and
   a message that says how to get a GUI build.
6. **Build-only dependencies stay private.** CLI11 and stb are linked through
   `$<BUILD_INTERFACE:...>`, md4c is folded into `dsb_app_ui` as objects, and SDL3 and the ImGui
   backends are private to `dsb_app_platform`. None of them appears in an installed interface.
7. **Applications stay independent.** An application's component library depends on Dear ImGui
   alone. Its `Describe` functions are templates over the visitor, so they need no DearStorybook
   header. For the demo library this is checked by the CTest test
   `Layering.DemoUiHasNoDearStorybookIncludes`.
8. **Story files see the story API and ImGui only.** They link `DearStorybook::dsb` and the
   component libraries, and `dsb_add_storybook()` compiles them with strict floating point.

All modules share the `include/` directory through `dsb_config`. A module could therefore include
another module's header without linking it; the call would then fail at link time unless the
code is inline. Rules 2 and 7 are checked mechanically; the others are kept by the target links
and by review.

## 4. Data flow through the facade

Each storybook process constructs exactly one `WorkbenchService` in `RunCli`
(`src/cli/cli.cpp`). It receives the global registry, the host adapter from
`dsb::CreateHostAdapter()` (null selects `DefaultHostAdapter`), and the `ProjectConfig` loaded
from `--config`, the storybook's baked-in config, or the first `dearstorybook.json` upwards from
the working directory. Every front end then calls that object.

```mermaid
flowchart TD
    dev["Developer or CI"] -->|"list, schema, docs, shot, test"| cli["dsb_cli commands"]
    agent["MCP client"] -->|"JSON-RPC lines on stdio"| sup["mcp::Supervisor<br/>process: mcp"]
    sup -->|"pipes"| worker["mcp::Server + dsb_mcp_tools<br/>process: mcp --worker"]
    person["Developer at the window"] --> shell["dsb_app_platform<br/>SDL3 + OpenGL 3"]
    shell --> wb["app_ui::Workbench"]

    cli --> svc["services::WorkbenchService"]
    worker --> svc
    wb --> svc

    svc --> snap["dsb_snapshot<br/>TestRunner, SnapshotStore"]
    svc --> rs["harness::RenderStory"]
    svc -->|"OpenSession"| sess["harness::StorySession"]
    snap --> rs
    rs --> sess
    sess --> reg["Registry, HostAdapter"]
    sess --> sw["render::SoftwareRenderer"]
```

### 4.1 CLI

1. `main()` (`src/main/main.cpp`) calls `dsb::Main`, which calls `cli::RunCli` with
   `Registry::Global()` and the storybook's baked-in name, config and snapshot directory.
2. CLI11 parses the command line; a parse error exits with code 2. A command line without a
   command means `gui` in a build with the GUI, and is a parse error in a headless build.
   Registration errors exit with code 4. The config is loaded and the service constructed.
3. The command calls one service method: `list` calls `ListStories` or `ListComponents`,
   `schema` calls `Schema`, `docs` calls `ComponentDocs`, `shot` calls `Render`, `test` calls
   `RunTests`.
4. The command prints the result to stdout, as a table or as JSON with `--json`, and writes
   files where asked: the PNG of `shot`, the JUnit XML and HTML report of `test`. Diagnostics go
   to stderr. The exit code follows `cli::ExitCode`.

Details of every command: [cli.md](cli.md).

### 4.2 MCP server

`mcp` runs as a supervisor by default ([ADR 0003](adr/0003-mcp-supervisor.md)). Two processes of
the same storybook program are involved, each with its own `WorkbenchService`:

- The **supervisor** (`mcp`) reads the client's lines on stdin and writes replies on stdout. It
  serves two tools itself: `reload` (run `build.command` from the config, then restart the
  worker) and `get_logs` (its own log, into which every worker's stderr is relayed). Lines that
  are not JSON-RPC messages are answered by its own `mcp::Server`. Everything else is forwarded
  to the worker unchanged, and the worker's replies are matched to requests by ID and worker
  generation; a request whose ID an unanswered one still uses is refused with error -32600.
- The **worker** (`mcp --worker`, with `--allow-write`, `--config`, `--snapshots` and
  `--log-level` passed on, in the same working directory) serves in process: `StdioTransport`
  feeds `mcp::Server::HandleLine`, which dispatches to the tool, resource, prompt or skill
  registered by `mcp_tools::RegisterWorkbench`. A tool reads its arguments, calls one service
  method, and returns structured content plus, for drawing tools, PNG image blocks.

```mermaid
sequenceDiagram
    participant C as MCP client
    participant S as Supervisor (mcp)
    participant W as Worker (mcp --worker)
    participant B as build.command
    C->>S: initialize
    S->>W: initialize (kept for replay)
    W-->>S: result
    S-->>C: result
    C->>S: tools/call render
    S->>W: tools/call render
    W-->>S: structured result + PNG
    S-->>C: structured result + PNG
    C->>S: tools/call reload
    S->>B: run the build
    B-->>S: exit code and output
    S->>W: close stdin, wait, kill after the timeout
    Note over S,W: a new worker starts and receives the kept initialize and initialized
    S-->>C: built, restarted, diagnostics
```

When the worker dies on its own, each request it left unanswered gets error -32000 with the exit
code and the last 20 lines of its stderr, and the next message starts a new worker.

With `--no-supervisor` (or when the program cannot find its own executable path), the `mcp`
process serves in process as the worker does, without `reload`. Protocol details, tools,
resources and the skill: [mcp.md](mcp.md).

### 4.3 GUI

1. `gui` resolves `--story`, `--mode` and `--args` the way `shot` does, so a typo exits with code 3
   before any window opens, in every build. A build without the GUI then exits with code 5;
   otherwise `gui` calls `cli::LaunchWorkbench`.
2. `LaunchWorkbench` builds an `app_ui::Workbench` over the service, wraps it in a
   `PlatformClient`, and calls `app_platform::RunPlatformApp`. The shell opens an SDL3 window
   with an OpenGL 3.2 core context, creates the workbench's ImGui context with the SDL3 and
   OpenGL 3 backends, and calls the client once per frame.
3. Each frame, `Workbench::Frame` draws the panels. `StoryHost` holds the selected story's
   `StorySession`, opened through `WorkbenchService::OpenSession`, and steps it once with the
   canvas input (mouse, keys and text mapped into canvas pixels). The session draws in its own
   ImGui context and the software renderer captures the frame. The platform sends typed text
   only while the workbench's context asks for it, so while the canvas has the keys and a text
   field of the story wants them (`StorySession::WantsTextInput`), the canvas asks for it right
   after the story's frame, as a field of the workbench would.
4. `CanvasTexture` copies the capture into a user `ImTextureData` of the workbench's context and
   queues its upload. The canvas panel draws it with `ImGui::Image`; the OpenGL 3 backend uploads
   and draws it with the rest of the workbench. The workbench draws at the display's rate while a
   story is open, but a frame that draws exactly what the last one drew (same draw data,
   background and textures, compared byte for byte) keeps the capture: the session does not
   rasterize it again, and the texture is not copied or uploaded again. A frame that differs only
   in part is redrawn only there: the session compares the two frames' triangles and rasterizes
   the rectangle where they differ into the previous capture, and the texture copies and uploads
   only that rectangle (`StorySession::CaptureDamage`, [ADR 0005](adr/0005-incremental-canvas-raster.md)).

The GUI uses the service for discovery (`Stories`, `Modes`), for the Docs panel (`GetStory`,
`Schema`, and `Render` for story thumbnails) and for the save-as-story dialog (`SaveStory`).
Other panels work on the live session the service handed out: the Controls panel edits the
session's props through `dsb_controls`, the Code panel builds the C++ snippet from them with
`describe::BuildCppSnippet`, and the Actions and Logs panels read the session's action log and
log capture. The story context and the canvas texture are described in
[ADR 0004](adr/0004-story-context-isolation.md).

The hidden `screenshot-ui` command and the UI tests run the same `dsb_app_ui` code without a
window: an ImGui context drawn by the software renderer instead of OpenGL.

In the web build (Emscripten) the steps are the same, with three differences. The shell creates a
WebGL 2 context on a canvas that fills the page. `RunPlatformApp` does not loop: it registers
`MainLoop::Refresh` with the browser, which calls it once per display refresh, and returns, so
the loop owns the client and the shell (`run_platform_app_web.cpp`). Settings go to the page's
`localStorage` (`settings_storage_web.cpp`), saved whenever the page is hidden. See
[web.md](web.md#how-it-works).

## 5. Processes and threads

- A storybook is one process per command. `mcp` adds one worker process at a time.
- ImGui, story sessions and the `IM_ASSERT` hook belong to one thread. Sessions take turns making
  their contexts current; a session's context is current only while it draws.
- Child processes (`ChildProcess` in `dsb_base`) drain stdout and stderr on background threads.
  The supervisor reads the client on its main thread and writes worker replies from the worker's
  reader thread, one line at a time.
- The global logger writes to stderr by default. The `mcp` command installs a `LogStore` as the
  sink, which keeps recent messages for `get_logs` and still writes them to stderr; stdout
  carries protocol lines only.
