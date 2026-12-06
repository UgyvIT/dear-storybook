# Integration

This page shows how to add a storybook to your CMake project: with an installed DearStorybook
(`find_package`), as a subdirectory or through `FetchContent`. It documents
`dsb_add_storybook`, the build options and the presets of this repository.

## Requirements

- CMake 3.25 or newer. With CMake 3.28 or newer, fetched dependencies stay out of the `all`
  target.
- A C++20 compiler. The project is built and tested with GCC 13.3 on Linux x86-64. Clang, MSVC
  and macOS have presets but are not verified yet.
- Ninja, for the presets of this repository. Your own project may use any generator.
- For the workbench window (`DSB_BUILD_GUI=ON`, the default): SDL3 and OpenGL. SDL3 is built from
  source; on Linux it needs the development files of X11 or Wayland, and the configure step
  names a missing package. Turn `DSB_BUILD_GUI` off for a headless build that needs neither.

Every other dependency (Dear ImGui, nlohmann/json, magic_enum, CLI11, stb, md4c, and GoogleTest
for the tests) is downloaded at configure time from a pinned URL and checked against its SHA-256.
Downloads are cached in `DSB_DOWNLOAD_CACHE` (default `.deps` in the DearStorybook source
directory), so several build trees download each archive once.

## What a storybook project contains

```text
my_project/
  CMakeLists.txt
  dearstorybook.json             optional project config
  components/                    your component library: Dear ImGui only
    Greeting.h
    Greeting.cpp
  storybook/
    CMakeLists.txt               dsb_add_storybook(...)
    MyAdapter.cpp                optional host adapter
    conventions.md               optional project conventions for agents
    stories/
      Greeting.stories.cpp
    __snapshots__/               baselines, committed
```

- The component library links Dear ImGui only, never DearStorybook. See
  [Writing components](writing-components.md).
- The story files and the adapter are compiled into the storybook. See
  [Writing stories](writing-stories.md) and
  [Modes and the host adapter](modes-and-host-adapter.md).
- `dearstorybook.json` is described in [Command line](cli.md#the-project-config-dearstorybookjson).

The demo in `examples/demo` has exactly this structure: `examples/demo/ui` is the library and
`examples/demo/storybook` the storybook.

## Dear ImGui

The component library and the storybook must use the same Dear ImGui. DearStorybook builds it
as `DearStorybook::imgui`, with its own `imconfig` (deterministic math, `IM_ASSERT` routed to the
test harness; see [Determinism](determinism.md)). Link your component library to it:

```cmake
target_link_libraries(my_components PUBLIC DearStorybook::imgui)
```

If your project already builds Dear ImGui (1.92 or newer, docking branch), pass that target as
`DSB_IMGUI_TARGET` instead. DearStorybook then links against it, and its math and assertions are
yours. That has three costs: snapshots are reproducible only on one platform and toolchain, an
`IM_ASSERT` ends the process instead of failing one story, and the GUI and install rules cannot
be built (set `DSB_BUILD_GUI=OFF` and `DSB_INSTALL=OFF`).

With `DSB_DETERMINISTIC_IMGUI` (the default), Dear ImGui is built with
`IMGUI_DISABLE_OBSOLETE_FUNCTIONS`, so your components must use the current API.

## Option 1: find_package after installing

Build and install DearStorybook once:

```sh
cmake --preset release
cmake --build --preset release
cmake --install build/release --prefix "$HOME/.local/dearstorybook"
```

The install contains:

| Path | Content |
| --- | --- |
| `include/dsb/` | the public headers |
| `include/dearstorybook/imgui/` | Dear ImGui's headers with DearStorybook's configuration |
| `lib/` | the static libraries, Dear ImGui included |
| `lib/cmake/DearStorybook/` | `DearStorybookConfig.cmake`, `DearStorybookConfigVersion.cmake`, the exported targets, `DsbStorybook.cmake`, `DsbDeterminism.cmake`, `DsbStorybookInfo.cpp.in` |
| `share/dearstorybook/main.cpp` | the `main()` every storybook executable compiles |

Then, in your project:

```cmake
cmake_minimum_required(VERSION 3.25)
project(MyProject LANGUAGES CXX)

find_package(DearStorybook 0.1 CONFIG REQUIRED)

add_library(my_components STATIC components/Greeting.cpp)
target_include_directories(my_components PUBLIC components)
target_link_libraries(my_components PUBLIC DearStorybook::imgui)
target_compile_features(my_components PUBLIC cxx_std_20)
dsb_target_deterministic_fp(my_components)

dsb_add_storybook(my_storybook
    STORIES storybook/stories/Greeting.stories.cpp
    LINK my_components
    CONFIG dearstorybook.json)
```

```sh
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="$HOME/.local/dearstorybook"
cmake --build build
build/my_storybook list
```

The version check accepts any 0.1.x (`SameMinorVersion`). The install also puts the dependencies
the package needs into the same prefix: nlohmann/json, magic_enum and, when built with the GUI,
SDL3. The package finds them there. To require the window, ask for the component:

```cmake
find_package(DearStorybook 0.1 CONFIG REQUIRED COMPONENTS GUI)
```

### The consumer example

`examples/consumer` is the smallest complete project of this kind: one component (`greeting.h`,
`greeting.cpp`) and one story file. Its `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.25...3.31)

project(DearStorybookConsumer LANGUAGES CXX)

find_package(DearStorybook 0.1 CONFIG REQUIRED)

# The application's own component library: plain Dear ImGui, no DearStorybook.
add_library(greeting STATIC greeting.cpp greeting.h)
target_include_directories(greeting PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(greeting PUBLIC DearStorybook::imgui)
target_compile_features(greeting PUBLIC cxx_std_20)

dsb_add_storybook(consumer_storybook
    STORIES greeting.stories.cpp
    LINK greeting
    NO_TESTS)
```

Build it against an install:

```sh
cmake -S examples/consumer -B build/consumer -DCMAKE_PREFIX_PATH=<DearStorybook prefix>
cmake --build build/consumer
build/consumer/consumer_storybook list
```

It lists `example-greeting--default` and `example-greeting--loud`.

The CTest test `install_consumer` (`tests/install`) does exactly this: it installs the current
build into a fresh prefix, configures and builds `examples/consumer` against it, and runs the
storybook. It is labelled `install` and left out of the normal test presets because it builds a
second project. Run it with:

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset install
```

## Option 2: add_subdirectory

With DearStorybook in your tree, for example as a git submodule:

```cmake
set(DSB_BUILD_GUI OFF)            # optional: no SDL3, no window
add_subdirectory(third_party/dear-story-book)

target_link_libraries(my_components PUBLIC DearStorybook::imgui)
dsb_add_storybook(my_storybook STORIES storybook/stories/Greeting.stories.cpp LINK my_components)
```

Embedded, DearStorybook builds no tests, no demo and no install rules (`DSB_BUILD_TESTS`,
`DSB_BUILD_DEMO` and `DSB_INSTALL` default to off when it is not the top-level project); the GUI
stays on unless you turn it off. `dsb_add_storybook` and `dsb_target_deterministic_fp` are
available after `add_subdirectory`.

## Option 3: FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(DearStorybook
    GIT_REPOSITORY <URL of the DearStorybook repository>
    GIT_TAG <commit>)
set(DSB_BUILD_GUI OFF)            # optional
FetchContent_MakeAvailable(DearStorybook)

dsb_add_storybook(my_storybook STORIES storybook/stories/Greeting.stories.cpp LINK my_components)
```

The defaults are those of `add_subdirectory`. There are no release tags yet, so pin a commit.
Unlike the `find_package` route, this one is not covered by a test in the repository.

## dsb_add_storybook

```cmake
dsb_add_storybook(<name>
    STORIES <files>...
    [ADAPTER <files>...]
    [LINK <targets>...]
    [CONFIG <file>]
    [SNAPSHOT_DIR <dir>]
    [NO_TESTS])
```

| Argument | Meaning |
| --- | --- |
| `<name>` | The name of the executable and the prefix of every target it creates. It also names the MCP server's skill. |
| `STORIES` | Required. The `*.stories.cpp` files, and any helper sources they share. |
| `ADAPTER` | The host adapter: the file with `DSB_REGISTER_HOST_ADAPTER` and its helpers. Without it, stories use the default adapter. |
| `LINK` | The libraries the stories draw: your component library, and `DearStorybook::assets` if you use the embedded fonts. |
| `CONFIG` | The project's `dearstorybook.json`, baked in as the default config, so the storybook finds it from any working directory. |
| `SNAPSHOT_DIR` | Baselines, when the config names no `snapshotDir`. Default: `__snapshots__` in the current source directory. |
| `NO_TESTS` | Register no CTest tests. |

Relative paths are relative to the current source directory. Unknown arguments or a missing
`STORIES` stop the configure step.

Built with Emscripten, `<name>` is a web page instead of a program: `<name>.html`, `.js` and
`.wasm` in `${CMAKE_BINARY_DIR}/web`, with the config embedded, and without the tests and the
update target. See [the workbench in the browser](web.md#your-own-storybook).

It creates:

| Target | What it is |
| --- | --- |
| `<name>_stories` | An object library of the story and adapter files, linking `DearStorybook::dsb` and `LINK`, compiled with strict floating point. An object library, because stories register themselves from static objects, which a linker would drop from a static library. |
| `<name>` | The executable: the stories, `DearStorybook::workbench` (the command line, the MCP server and, when built, the window) and a generated source with the name, config and snapshot directory. |
| `<name>.smoke`, `<name>.snapshots` | CTest tests, labelled `snapshot` (unless `NO_TESTS`). See [Visual testing](visual-testing.md#ctest). |
| `<name>_update_baselines` | A custom target that runs `<name> test --update-baselines`. |

DearStorybook's own warning and clang-tidy settings are not applied to `<name>_stories`; apply
your project's settings to it as you would to any target.

The demo's call, `examples/demo/storybook/CMakeLists.txt`:

```cmake
dsb_add_storybook(demo_storybook
    STORIES
        stories/Alert.stories.cpp
        stories/Avatar.stories.cpp
        # ... one file per component, and the shared DataTableRows.cpp and .h
        stories/TextField.stories.cpp
    ADAPTER
        DemoAdapter.cpp
        DemoFonts.cpp
        DemoFonts.h
        DemoModes.cpp
        DemoModes.h
    LINK
        demo_ui
        DearStorybook::assets
    CONFIG "${PROJECT_SOURCE_DIR}/dearstorybook.json")
```

### Strict floating point for your components

```cmake
dsb_target_deterministic_fp(my_components)
```

compiles a target with strict IEEE floating point (`-ffp-contract=off -fno-fast-math` with GCC
and Clang, `/fp:precise` with MSVC, SSE2 math on 32-bit x86). `dsb_add_storybook` applies it to
the stories; apply it to your component library too, so that the same source gives the same
pixels with every compiler. The demo does it for `demo_ui`. See [Determinism](determinism.md).

## Targets

| Target | Use |
| --- | --- |
| `DearStorybook::imgui` | Dear ImGui with DearStorybook's configuration. Your component library links it. |
| `DearStorybook::dsb` | What a story file compiles against: the story API (`dsb/dsb.h`) and Dear ImGui. `dsb_add_storybook` links it. |
| `DearStorybook::workbench` | What a storybook executable links besides its stories. `dsb_add_storybook` links it. |
| `DearStorybook::assets` | The embedded fonts (Inter, JetBrains Mono, Lucide icons), for host adapters that want them. |

The other exported targets are the internal modules these depend on.

## Build options

| Option | Default | Meaning |
| --- | --- | --- |
| `DSB_BUILD_GUI` | `ON` | Build the workbench window (SDL3 and OpenGL). Off: a headless build; `gui` reports that it is unavailable. |
| `DSB_BUILD_TESTS` | on when top-level | Build DearStorybook's test suite. |
| `DSB_BUILD_DEMO` | on when top-level | Build the demo library and its storybook. |
| `DSB_INSTALL` | on when top-level | Generate install rules and the package configuration. |
| `DSB_DETERMINISTIC_IMGUI` | `ON` | Build Dear ImGui with the deterministic math configuration. |
| `DSB_IMGUI_TARGET` | empty | Use an existing Dear ImGui target instead of the bundled one; see [Dear ImGui](#dear-imgui). |
| `DSB_USE_SYSTEM_DEPS` | `OFF` | Try `find_package` before downloading dependencies. |
| `DSB_DOWNLOAD_CACHE` | `<DearStorybook source>/.deps` | Where downloaded archives are cached. |
| `DSB_WARNINGS_AS_ERRORS` | `OFF` | Compiler warnings in DearStorybook's own targets fail the build. |
| `DSB_ENABLE_SANITIZERS` | `OFF` | AddressSanitizer and UndefinedBehaviorSanitizer. |
| `DSB_ENABLE_COVERAGE` | `OFF` | gcov instrumentation and a coverage report target. |
| `DSB_ENABLE_CLANG_TIDY` | `OFF` | Run clang-tidy while compiling DearStorybook's own targets. |

## Presets

`CMakePresets.json` defines these configure presets. Each builds into `build/<preset>` with
Ninja; build and test presets of the same name exist for each (test presets run 2 tests at a
time and exclude the `install` label).

| Preset | Build type | Window | Purpose |
| --- | --- | --- | --- |
| `dev` | Debug | yes | Day-to-day development with the workbench. |
| `dev-headless` | Debug | no | Without a display or SDL3: the command line, tests and MCP. |
| `release` | RelWithDebInfo | yes | An optimized build, for installing. |
| `asan` | Debug | no | AddressSanitizer and UBSan. |
| `coverage` | Debug | no | Coverage instrumentation. |
| `tidy` | Debug | no | clang-tidy during the build (build preset only). |
| `ci-linux-gcc`, `ci-linux-clang` | Debug | yes | Warnings as errors, GCC or Clang; Linux hosts only. |
| `ci-windows-msvc` | Debug | yes | Warnings as errors, MSVC; Windows hosts only. |
| `ci-macos` | Debug | yes | Warnings as errors; macOS hosts only. |
| `emscripten` | Release | in the page | The workbench as a web page; needs an activated emsdk. `tools/build-web.sh` runs it in Docker. Builds with Unix Makefiles, which the emsdk image has, and without tests. |

The `ci-*` presets are meant for a CI workflow, which the repository does not have yet. The test
preset `install` runs only the `install_consumer` test, on the `dev` build tree.

```sh
cmake --preset dev-headless
cmake --build --preset dev-headless
ctest --preset dev-headless
ctest --preset dev-headless -L snapshot    # only the storybooks' own tests
```

The design behind the build and the module layout is in [Architecture](architecture.md).
