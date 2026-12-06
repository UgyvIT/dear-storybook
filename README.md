# DearStorybook

A component workbench for [Dear ImGui](https://github.com/ocornut/imgui). It shows every component
in isolation, with every prop editable live, in every theme, density, scale and viewport. It also
gives you deterministic snapshot tests, a command line for CI and an MCP server for AI agents.

![The workbench showing the demo's data table, its controls and the story tree](docs/images/workbench.png)

You describe a component's props once, with a small `Describe` function. From that one
description DearStorybook builds:

- **the workbench** (`gui`): a story tree, a canvas with rulers, grid, zoom and forced states
  (hover, pressed, focus, disabled), editable controls, action and log panels, generated docs and
  code;
- **visual tests** (`test`): smoke tests for every story, and pixel snapshots that come out
  identical on every machine, because a software rasterizer draws them;
- **a command line** (`list`, `schema`, `docs`, `shot`, `test`) for scripts and CI, with JUnit
  and HTML reports;
- **an MCP server** (`mcp`), so that an AI agent can find, render, compare and test stories, write
  new components following your conventions, and rebuild after changing the source.

## Quick start

DearStorybook needs CMake 3.25 or newer, Ninja and a C++20 compiler. The build fetches
everything else, including Dear ImGui and, for the window, SDL3.

```sh
cmake --preset dev                      # the workbench window (SDL3 + OpenGL)
cmake --build --preset dev
build/dev/examples/demo/storybook/demo_storybook          # opens the workbench on the demo
```

Without a display, use the headless preset. It builds everything except the window:

```sh
cmake --preset dev-headless
cmake --build --preset dev-headless
build/dev-headless/examples/demo/storybook/demo_storybook list
build/dev-headless/examples/demo/storybook/demo_storybook shot layout-card--default -o card.png
build/dev-headless/examples/demo/storybook/demo_storybook test
ctest --preset dev-headless
```

### In the browser

The workbench also builds as a web page (WebAssembly and WebGL 2). The only prerequisite is
[Docker](https://docs.docker.com/get-docker/): Emscripten runs in the official
`emscripten/emsdk` image, pinned by version and digest, so nothing else is installed.

```sh
tools/build-web.sh                      # writes build/emscripten/web/demo_storybook.html
tools/build-web.sh --serve              # the same, then serves it on http://localhost:8080
```

Open http://localhost:8080/demo_storybook.html in a current browser. Browsers do not run
WebAssembly from `file://`, so the page must be served over HTTP; any static server will do,
for example `python3 -m http.server -d build/emscripten/web 8080`. The address can name a story
(`?story=feedback-alert--warning&mode=light`), and the Code panel copies such links. See
[the workbench in the browser](docs/web.md).

The demo storybook (`examples/demo`) documents and tests a small component library of 16
components: buttons, inputs, feedback, layout, navigation, a calendar and a data table. It is
built exactly as your own storybook would be.

## Your own storybook

A component is plain Dear ImGui code with a props struct. `Describe` lists the props, so the
workbench can edit them and the tests can vary them:

```cpp
struct GreetingProps {
  std::string_view name = "world";
  bool loud = false;  ///< Ends the greeting with an exclamation mark.
};

bool Greeting(const GreetingProps& props);

template <class V>
void Describe(GreetingProps& p, V& v) {
  v.field("name", p.name).doc("Who is greeted.");
  v.field("loud", p.loud);
}
```

Stories register themselves from a `*.stories.cpp` file:

```cpp
#include "dsb/dsb.h"

const dsb::Component<GreetingProps> kGreeting{
    .title = "Example/Greeting",
    .render = [](GreetingProps& props, dsb::Ctx& ctx) {
      if (Greeting(props)) {
        ctx.Action("wave", props.name);
      }
    },
    .stories = {
        {.name = "Default"},
        {.name = "Loud", .args = [](GreetingProps& p) { p.loud = true; }},
    }};
```

One CMake call builds the storybook program and registers its tests with CTest:

```cmake
find_package(DearStorybook 0.1 CONFIG REQUIRED)   # or add_subdirectory / FetchContent

dsb_add_storybook(my_storybook
    STORIES greeting.stories.cpp
    LINK my_components)
```

`examples/consumer` is this example as a complete project. See
[writing components](docs/writing-components.md), [writing stories](docs/writing-stories.md) and
[integration](docs/integration.md).

## Visual tests

```sh
my_storybook test                                  # smoke and snapshot tests, every story
my_storybook test --filter "Inputs/*" --theme dark,light --scale 100,200
my_storybook test --update-baselines               # accept the changes you have inspected
my_storybook test --junit report.xml --html report  # for CI
```

Baselines are PNG files in the project's snapshot directory, meant to be committed. A failing
case leaves the expected and actual images and a diff behind. See
[visual testing](docs/visual-testing.md) and [determinism](docs/determinism.md).

## AI agents (MCP)

`my_storybook mcp` serves the storybook over the Model Context Protocol on stdin and stdout. The
repository's [`.mcp.json`](.mcp.json) connects Claude Code to the demo:

```json
{
  "mcpServers": {
    "dear-storybook-demo": {
      "type": "stdio",
      "command": "build/dev-headless/examples/demo/storybook/demo_storybook",
      "args": ["mcp"]
    }
  }
}
```

The agent gets tools to list, inspect, render and compare stories, run the tests and read the
log. It also gets the component conventions and docs as resources, prompts for writing and
reviewing components, and the same workflows as a skill. Filesystem clients such as
[mcpfs](https://github.com/openai/mcpfs) read the skill. The server runs its work in a child
process. A story that crashes therefore costs one error reply, not the session. `reload` runs
your build and restarts the child on the new program, or returns the compiler's diagnostics.
Writing tools (accepting baselines, saving stories) are offered only with `--allow-write`. See
[MCP](docs/mcp.md).

## Documentation

- [Writing components](docs/writing-components.md): the props, result and `Describe` contract
- [Writing stories](docs/writing-stories.md): stories, args, states and viewports
- [Modes and the host adapter](docs/modes-and-host-adapter.md): themes, densities and scales
  for your own UI library
- [Visual testing](docs/visual-testing.md) and [determinism](docs/determinism.md)
- [Command line](docs/cli.md) and the `dearstorybook.json` project file
- [The workbench in the browser](docs/web.md): the web build, links and hosting
- [MCP](docs/mcp.md): connecting AI agents
- [Integration](docs/integration.md): CMake, FetchContent and `find_package`
- [Design](docs/design.md), [architecture](docs/architecture.md) and the
  [decision records](docs/adr/)

## Status

Version 0.1, under active development, built and tested on Linux. Windows and macOS
build configurations exist (`ci-windows-msvc`, `ci-macos` presets) but are not tested
regularly. On Windows, `reload` cannot relink a program that is running. The web build is built
with Emscripten 7.0.2 and checked in Chromium. Not available yet: a continuous integration
workflow. The project has no licence file yet. Third-party components and their licences are listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
