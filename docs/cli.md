# Command line

Every storybook is its own executable. `dsb_add_storybook(demo_storybook ...)` builds
`demo_storybook`; your project's storybook has the name you give it. This page calls it
`<storybook>` and uses the demo in examples. Build the demo and run commands from the repository
root:

```sh
cmake --preset dev-headless
cmake --build --preset dev-headless
build/dev-headless/examples/demo/storybook/demo_storybook list
```

The examples below shorten the path to `demo_storybook`.

## Synopsis

```text
<storybook> [GLOBAL OPTIONS] COMMAND [OPTIONS]
<storybook> [GLOBAL OPTIONS]
```

In a storybook built with the GUI (`DSB_BUILD_GUI=ON`, the `dev` preset), running it without a
command opens the workbench, as `gui` without options does. A headless build requires a command:
without one it prints `A subcommand is required` and exits with code 2.

| Command | Does |
| --- | --- |
| [`list`](#list) | List the stories, or the components. |
| [`schema`](#schema) | Print the JSON Schema of a component's or story's args. |
| [`docs`](#docs) | Print a component's reference as Markdown. |
| [`shot`](#shot) | Render one story to a PNG file. |
| [`test`](#test) | Run the smoke and snapshot tests. |
| [`mcp`](#mcp) | Serve the storybook to an AI agent over MCP on stdin and stdout. |
| [`gui`](#gui) | Open the workbench window. |

## Global options

Global options may be given before or after the command.

| Option | Meaning |
| --- | --- |
| `--config FILE` | The project config. Default: the storybook's own, if it was built with one; else `dearstorybook.json`, searched upwards from the working directory. See [Finding the config](#finding-the-config). |
| `--snapshots DIR` | The baseline directory, overriding the config. Relative to the working directory. |
| `--log-level LEVEL` | Diagnostics on stderr from this level up: `trace`, `debug`, `info` (default), `warn`, `error`. |
| `--version` | Print `<storybook> <version>`, such as `demo_storybook 0.1.0`, and exit. |
| `-h`, `--help` | Print help and exit. `<storybook> COMMAND --help` describes one command. |

## Ids, titles and globs

- A component id is the slug of its title: `Display/Status badge` is `display-status-badge`.
- A story id is `<component id>--<story slug>`: `display-status-badge--warning`.
- `--filter` takes comma-separated globs, matched against ids and title paths. `*` matches any run
  of characters, `/` included; `?` matches one character; ASCII letters ignore case.
  `'Display/*'`, `'*--default'` and `'display-*,inputs-*'` are all valid. Quote globs in the shell.

[Writing stories](writing-stories.md#ids-and-names) explains how ids are derived.

## list

```text
<storybook> list [--filter GLOB] [--components] [--json]
```

| Option | Meaning |
| --- | --- |
| `--filter GLOB` | Only stories (or components) matching these globs. |
| `--components` | List components instead of stories. |
| `--json` | Print JSON for scripts and agents. |

```console
$ demo_storybook list --filter 'Display/*'
ID                                         TITLE                                     PLAY
display-avatar--default                    Display/Avatar/Default
display-avatar--sizes                      Display/Avatar/Sizes
display-avatar--square                     Display/Avatar/Square
display-avatar--with-status                Display/Avatar/With status
display-status-badge--default              Display/Status badge/Default
display-status-badge--warning              Display/Status badge/Warning
display-status-badge--truncated-long-text  Display/Status badge/Truncated long text
display-status-badge--all-tones            Display/Status badge/All tones
display-status-badge--outline              Display/Status badge/Outline
9 stories
```

`PLAY` says `yes` for stories that declare a play script. `--components` prints the columns `ID`,
`TITLE` and `STORIES`. A filter that matches nothing prints an empty table and exits with 0.

With `--json`:

```json
{"stories": [{"id": "display-status-badge--default", "component": "display-status-badge",
              "name": "Default", "hasPlay": false}]}
```

and with `--components --json`, objects with `id`, `title`, `category`, `name`, `doc` and
`storyCount` in a `components` array.

## schema

```text
<storybook> schema ID [-o FILE]
```

Prints the JSON Schema (draft 2020-12) of the args. `ID` is a component id or title, or a story
id. For a story, the defaults in the schema are the story's args.

| Option | Meaning |
| --- | --- |
| `-o`, `--output FILE` | Write to a file instead of stdout. `-` is stdout. |

```sh
demo_storybook schema display-status-badge
demo_storybook schema "Display/Status badge"
demo_storybook schema display-status-badge--warning -o warning.schema.json
```

Each property has `type`, `default`, `description` (the field's `.doc`), `enum`, `minimum` and
`maximum` where they apply, and these extensions: `x-dsb-cppType` (the C++ type),
`x-dsb-control` (`checkbox`, `slider`, `drag`, `combo`, `text`, `multiline`, `suggest`, `color`,
`vec2`, `group`, `optional`, `list`), `x-dsb-unit`, `x-dsb-step`, `x-dsb-multiline` and
`x-dsb-hidden`. Read-only fields have `readOnly: true`. The root has
`"additionalProperties": false` and the props type as `x-dsb-cppType`. A struct that holds a list
of itself, such as a tree node, is written out where it is met first; inside, its own list refers
to it with `{"$ref": "#/$defs/TreeNode"}`, and the root keeps it under `$defs`.

## docs

```text
<storybook> docs ID [-o FILE]
```

Prints a component's reference as Markdown: the title, id, props type and function, the
component's docs, a props table (`Prop`, `Type`, `Default`, `Constraints`, `Description`) and a
section per story with its id, docs and a C++ snippet. `ID` is a component id or title; a story id
is an error that suggests the component.

| Option | Meaning |
| --- | --- |
| `-o`, `--output FILE` | Write to a file instead of stdout. `-` is stdout. |

```sh
demo_storybook docs display-status-badge -o status-badge.md
```

## shot

```text
<storybook> shot STORY [--mode MODE] [--args JSON|@FILE] [--state STATES] [--viewport VIEWPORT]
                       [--background ZONE] [-o FILE.png] [--metrics FILE.json]
```

Renders one story with the software renderer and writes a PNG. `STORY` is a story id.

| Option | Meaning |
| --- | --- |
| `--mode MODE` | One mode, such as `light,compact,150`. Default: `dark`. See [Modes](modes-and-host-adapter.md#mode-strings). |
| `--args JSON` | Args overrides as JSON, or `@file.json` to read them from a file (relative to the working directory). Fields not given keep the story's values. |
| `--state STATES` | Forced states, comma-separated: `hover`, `pressed`, `focus`, `disabled`, `loading`, `error`. |
| `--viewport VIEWPORT` | `phone`, `tablet`, `laptop`, `desktop`, `WxH` such as `800x600`, or `auto`. Overrides the viewport of the mode. |
| `--background ZONE` | `surface`, `sunken`, `frame` or `transparent`. |
| `-o`, `--output FILE.png` | The PNG file. Default: `<story-id>.png` in the working directory. |
| `--metrics FILE.json` | Also write metrics, logs, actions and the args used. `-` is stdout. |

```console
$ demo_storybook shot display-status-badge--warning --mode light,compact,150 -o badge.png
/work/dear-story-book/badge.png (202x78, light,compact,150)
```

The line on stdout names the file, its size and the canonical mode; with `--metrics -` stdout
holds the metrics JSON alone. Warnings the story logged
(story warnings, Dear ImGui usage errors it recovered from) go to stderr as
`warn: <message> (frame <n>, <source>)`; the image may look right and still be wrong.

The metrics file:

```json
{
  "story": "display-status-badge--warning",
  "mode": "light,compact,150",
  "image": {"width": 202, "height": 78},
  "metrics": {"vertices": 124, "indices": 366, "drawCommands": 1, "drawLists": 1,
              "renderTimeUs": 3, "imageWidth": 202, "imageHeight": 78,
              "warningCount": 0, "skippedCallbacks": 0},
  "logs": [],
  "actions": [],
  "args": {"text": "Waiting for truck", "tone": "Warning", "filled": true, "bold": false,
           "maxWidth": 0.0}
}
```

`renderTimeUs` varies from run to run; everything else is deterministic. `skippedCallbacks`
counts the `ImDrawCallback`s the software renderer did not run; see [Determinism](determinism.md).

## test

```text
<storybook> test [--filter GLOB] [--modes EXPR]... [--theme LIST] [--accent LIST]
                 [--density LIST] [--locale LIST] [--scale LIST] [--viewport LIST]
                 [--kinds smoke,snapshot] [--update-baselines] [--fail-fast]
                 [--junit FILE] [--html DIR] [--out DIR] [--json]
```

Runs the smoke and snapshot tests of the matching stories in their test modes. Everything about
the checks, baselines and reports is in [Visual testing](visual-testing.md).

| Option | Meaning |
| --- | --- |
| `--filter GLOB` | Only stories matching these globs. A filter that matches no story is an error. |
| `--modes EXPR` | Test in the modes of this mode matrix expression instead of each story's own. One expression per option; repeat the option for more. Expressions that are all blank are refused. |
| `--theme LIST` | Test every theme in this comma-separated list. |
| `--accent LIST` | Test every accent in the list. |
| `--density LIST` | Test every density in the list. |
| `--locale LIST` | Test every locale in the list. |
| `--scale LIST` | Test every scale in the list, such as `100,150`. |
| `--viewport LIST` | Test every viewport in the list, such as `phone,auto`. |
| `--kinds LIST` | The checks to run: `smoke`, `snapshot` or both (default). |
| `--update-baselines` | Write missing and changed baselines instead of failing. |
| `--fail-fast` | Stop at the first problem. |
| `--junit FILE` | Also write a JUnit XML report. |
| `--html DIR` | Also write an HTML report into this directory (`DIR/index.html`). |
| `--out DIR` | Where failed cases leave their actual and diff images. Default: `outputDir` from the config. |
| `--json` | Print the whole run as JSON instead of the case lines and the summary. |

Any `--modes` or axis list replaces the stories' own modes and the config's `defaultModes` for
the run. How they combine is described in
[Modes and the host adapter](modes-and-host-adapter.md#mode-matrices).

```sh
demo_storybook test
demo_storybook test --filter 'Inputs/*' --modes light,compact --modes dark,200
demo_storybook test --theme dark,light --scale 100,150 --kinds snapshot
demo_storybook test --junit dsb-out/junit.xml --html dsb-out/report
demo_storybook test --filter 'inputs-checkbox--*' --update-baselines
```

Each case is printed as it finishes, then a summary, then the report paths:

```text
PASS     smoke     display-status-badge--warning  dark,normal,100
PASS     snapshot  display-status-badge--warning  dark,normal,100
...
PASSED: 14 cases, 14 passed in 11 ms
JUnit report: /work/dear-story-book/dsb-out/junit.xml
HTML report: /work/dear-story-book/dsb-out/report/index.html
```

The status labels are coloured only when stdout is a terminal, the `NO_COLOR` environment
variable is not set and `TERM` is not `dumb`.

## mcp

```text
<storybook> mcp [--allow-write] [--no-supervisor]
```

Serves the storybook over the Model Context Protocol: newline-delimited JSON-RPC on stdin and
stdout. It runs until stdin closes. [MCP](mcp.md) describes the tools, resources and prompts.

| Option | Meaning |
| --- | --- |
| `--allow-write` | Offer the tools that write files: `accept_baseline` and `save_story`. |
| `--no-supervisor` | Serve in this process: no `reload`, and a crashing story ends the server. |

## gui

```text
<storybook> gui [--story STORY] [--mode MODE] [--args JSON|@FILE]
```

Opens the workbench window; in a build with the GUI, running the storybook without a command
does the same. It needs a storybook built with `DSB_BUILD_GUI=ON` (the `dev` preset). The options
are checked first, so a typo in them exits with code 3 in every build; a headless build then
prints `error: This storybook was built without the GUI; configure it with -DDSB_BUILD_GUI=ON
(the 'dev' preset does)` and exits with code 5.

| Option | Meaning |
| --- | --- |
| `--story STORY` | The story to open first. Default: the one open when the workbench last closed, else the first story. |
| `--mode MODE` | The mode to open it in, such as `light,compact,phone`. |
| `--args JSON` | Props for the story of `--story`, which they need: JSON, or `@file`. Props the story does not take exit with code 3. |

```sh
build/dev/examples/demo/storybook/demo_storybook gui --story inputs-checkbox--checked --mode light
```

The workbench's mode pickers offer the host's themes, scales and viewport presets. A mode may
also have a scale or a viewport size of its own, such as `--mode dark,175,800x600`: the picker
then lists it after the offered values, selected, until another one is picked.

In the web build, the page's address gives these options:
`demo_storybook.html?story=inputs-checkbox--checked&mode=light` runs the command above. See
[the workbench in the browser](web.md#links).

## Hidden options and commands

These are not listed by `--help`. They exist for the project's own tests and tools and may
change:

| Option | Meaning |
| --- | --- |
| `mcp --worker` | Run as the worker process of the MCP supervisor. The supervisor passes it; never use it yourself. |
| `gui --quit-after-frames N` | Close the window after `N` frames (used by the GUI tests). |
| `screenshot-ui -o FILE.png` | Draw the whole workbench, not just a story, into a PNG with the software renderer. Works in headless builds. Options: `--story`, `--mode`, `--args` as for `gui` (but it restores no settings: without `--story` and `--mode` it draws the first story in the default mode), `--size WxH` (default `1440x900`), `--theme dark|light` (the workbench's own theme, default `dark`), `--scale F` (content scale, default `1`). |

## Output discipline

- Results go to stdout: tables, JSON, Markdown, the written file's path, test lines and the
  summary. Scripts can parse stdout.
- Errors and diagnostics go to stderr. An error is one line, `error: <message>`, followed by
  ` (at <location>)` when the error names a place in a JSON document, such as an args field:

  ```text
  error: 'tone' has no enumerator 'Purple' (one of: Neutral, Info, Success, Warning, Danger) (at /tone)
  error: Unknown property 'snapshotDirs'; did you mean 'snapshotDir'? in /work/dear-story-book/dearstorybook.json (at /snapshotDirs)
  ```

- Unknown names suggest the closest valid one where there is one.
- `mcp` writes protocol messages only to stdout. Its log goes to stderr (and to `get_logs`).
- Files are written atomically: a temporary file is renamed over the target.

## Exit codes

| Code | Meaning |
| --- | --- |
| 0 | Success. For `test`: every case passed, was skipped or was updated. |
| 1 | `test` ran and a case failed, missed its baseline or had an error. |
| 2 | The command line is wrong: an unknown option or command, a missing or invalid value, or no command in a headless build. |
| 3 | A runtime error: an unknown story or component, invalid args JSON or mode, an invalid config, a file that cannot be read or written (standard output included), or no story for `test` (a storybook without stories, or a `--filter` that matches none). |
| 4 | The storybook's registrations conflict. Every command refuses to run and lists the conflicts. |
| 5 | The feature is not part of this build: `gui` in a storybook built without the GUI. |

Registration errors are checked as soon as the command line parses, before anything else: a broken
storybook fails every command with code 4, though `--help`, `--version` and a wrong command line
are answered first. Stories that share an id, and a second host adapter, are such errors:

```text
error: Stories 'Long text' and 'Long  text' of 'Display/Status badge' have the same id 'display-status-badge--long-text'
The storybook's registrations conflict; fix the registrations above.
```

## The project config: dearstorybook.json

A JSON object; every key is optional. Relative paths are relative to the directory of the config
file, which is also the project root. Unknown keys and out-of-range values are errors, with the
closest key name suggested.

The repository's own config, used by the demo:

```json
{
  "snapshotDir": "examples/demo/storybook/__snapshots__",
  "outputDir": "dsb-out",
  "conventionsFile": "examples/demo/storybook/conventions.md",
  "storiesDir": "examples/demo/storybook/stories",
  "defaultModes": [
    "dark",
    "light",
    "high-contrast",
    "dark,compact",
    "dark,spacious",
    "dark,150",
    "dark,200"
  ],
  "build": {
    "command": ["cmake", "--build", "--preset", "dev-headless", "--target", "demo_storybook"]
  }
}
```

### Keys

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `$schema` | string | | Ignored; allowed so editors can attach a schema. |
| `snapshotDir` | path | the `SNAPSHOT_DIR` of `dsb_add_storybook` (default `__snapshots__` next to its `CMakeLists.txt`); `<root>/__snapshots__` otherwise | Where baselines live; it cannot be empty. `--snapshots` overrides it. |
| `outputDir` | path | `<root>/.dearstorybook/out` | Where `test` leaves actual and diff images. `test --out` overrides it. |
| `conventionsFile` | path | none | Markdown with your project's component rules. The MCP resource `dsb://conventions` appends it under "Project conventions". If it cannot be read, a note says so in its place. |
| `storiesDir` | path | none | The directory under which `save_story` (MCP) and "Save as story" (GUI) may append saved stories. Without it, appending is refused. |
| `defaultModes` | array of strings | `["dark", "light", "dark,compact", "dark,spacious", "dark,150", "dark,200"]` | The mode matrix expressions every story without its own `.modes` is tested in. Must name at least one mode. |
| `diff` | object | | Snapshot comparison settings; below. |
| `build` | object | | How the MCP tool `reload` rebuilds the storybook; below. |
| `mcp` | object | | MCP server settings; below. |

`diff`:

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `threshold` | number, 0 to 1 | `0.1` | Per-pixel colour distance that counts as a difference. |
| `ignoreAntialiasing` | bool | `true` | Do not count pixels detected as anti-aliasing. |
| `maxDiffRatio` | number, 0 to 1 | `0` | Share of pixels allowed to differ. |
| `maxDiffPixels` | integer, 0 to 268435456 (16384²) | `0` | Number of pixels allowed to differ. |

See [Visual testing](visual-testing.md#diffs-and-tolerances).

`build`:

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `command` | array of strings | none | The build command: the program (looked up on `PATH`; a relative path with a directory, such as `./scripts/build.sh`, starts from `cwd`) and its arguments, run without a shell. Without it, `reload` fails and says so. |
| `cwd` | path | the project root | The directory the command runs in; not empty. |
| `timeoutSec` | integer, 1 to 86400 | `600` | The command is stopped after this many seconds. |

`mcp`:

| Key | Type | Default | Meaning |
| --- | --- | --- | --- |
| `imageMaxSide` | integer, 64 to 8192 | `1024` | The longest side, in pixels, of images the MCP server returns. Larger renders are scaled down. |

### Finding the config

The first of these that applies:

1. `--config FILE`, relative to the working directory. The file must exist:
   `error: No config file at '...'`, exit code 3.
2. The config baked into the storybook by `dsb_add_storybook(... CONFIG file)`, if that file still
   exists. The demo bakes in the repository's `dearstorybook.json`, so it finds its config from
   any working directory.
3. The first `dearstorybook.json` found in the working directory or one of its parents, up to the
   file system root.
4. None: every key takes its default, and the project root is the working directory.

Then `--snapshots DIR` replaces `snapshotDir`.

A config that exists but is invalid is an error (exit code 3) for every command:

```text
error: '/diff/threshold' must be between 0 and 1 in /work/dear-story-book/dearstorybook.json
```
