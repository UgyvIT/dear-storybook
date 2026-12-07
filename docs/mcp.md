# MCP

Every storybook is also a [Model Context Protocol](https://modelcontextprotocol.io) server.
`<storybook> mcp` gives an AI agent the same view of your components that you have in the
workbench: it can list and read stories, render them in any mode and with any args, compare
them across modes, run the tests, look at diffs, read the server's log, and rebuild the storybook
after it changed C++ source. It also gets your component conventions, the components' docs,
prompts for common tasks and a skill.

The examples use the demo storybook, `demo_storybook`.

## Connecting a client

The server speaks MCP over stdio: it reads one JSON-RPC message per line on stdin and writes one
per line on stdout. Build the storybook first:

```sh
cmake --preset dev-headless
cmake --build --preset dev-headless --target demo_storybook
```

### .mcp.json

Clients that read a project's `.mcp.json`, Claude Code among them, start the server on their own.
The repository's `.mcp.json`:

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

The relative `command` is resolved against the directory the client was started in, which
should be the repository root. For your own project, point `command` at your storybook's
executable and add `--allow-write` to `args` if the agent may write baselines and stories
(see [Writing tools](#writing-tools---allow-write)).

The storybook finds its project config the same way as on the command line (see
[Command line](cli.md#finding-the-config)). A storybook built with
`dsb_add_storybook(... CONFIG ...)` finds its config from any working directory.

### Claude Code

Claude Code picks up `.mcp.json` when it is started in the repository root, and asks once
whether to trust the project's servers. To register a server without the file, use
`claude mcp add`:

```sh
claude mcp add dear-storybook-demo -- "$PWD/build/dev-headless/examples/demo/storybook/demo_storybook" mcp
```

`claude mcp list` shows whether it connected, and `/mcp` inside a session shows its tools.

### Filesystem clients such as mcpfs

[mcpfs](https://github.com/openai/mcpfs) and similar clients show an MCP server as files. They
read listed resources and skills: the conventions, each component's docs and schema, each story's
image, and the skill under `skills/demo-storybook/`. They do not expand resource templates or
use prompts, which is why every story's image is listed as a resource of its own.

### Other clients

Any client that can start a stdio server works. Give it the executable and the argument `mcp`,
and start it in the project directory (or rely on a baked-in config).

## Processes: the supervisor

By default `mcp` runs as a supervisor over a worker process:

```text
client  <-- stdio -->  demo_storybook mcp  <-- stdio -->  demo_storybook mcp --worker
                       (supervisor)                       (renders, tests, answers tools)
```

- The supervisor starts the worker with the same working directory and the same
  `--allow-write`, `--config`, `--snapshots` and `--log-level`.
- It relays messages in both directions. It answers some itself: lines that are not valid
  JSON-RPC, lines over the size limit, and the tools `reload` and `get_logs`. Because of that,
  replies can arrive in a different order than requests; match them by id. A request that
  reuses the id of one not answered yet is refused with `-32600` ("The id 7 is still in use by
  tools/call render, not answered yet; give each request an id of its own"), as its reply could
  not be told apart.
- When the worker crashes (a story dereferences a null pointer, an assertion aborts), only the
  requests it had not answered fail, each with error `-32000`:

  ```json
  {"code": -32000,
   "message": "The worker crashed while serving tools/call render; the next request starts a new one",
   "data": {"exitCode": -11, "stderr": "<the worker's last 20 stderr lines>"}}
  ```

  `exitCode` is negative for a signal (`-11` is SIGSEGV). The next message starts a new worker.
  The supervisor replays the client's `initialize` to it, so the session continues without the
  client noticing anything but the one error.
- If a worker cannot be started, requests fail with `-32000` and "The worker could not be
  started: ...". The next message tries again.
- When stdin closes, the supervisor stops the worker and exits with 0. When a reply cannot be
  written, the client is gone: it reads no further, stops the worker and exits with 3.

See [ADR 0003](adr/0003-mcp-supervisor.md) for why the server is split this way.

### --no-supervisor

```sh
demo_storybook mcp --no-supervisor
```

serves everything in one process. There is no `reload` tool, and a crashing story ends the
server. Use it for debugging the server itself. If the program cannot find its own executable,
`mcp` falls back to this mode and logs a warning.

## Writing tools: --allow-write

Without `--allow-write`, the server writes no project files. The tools that write are not even
listed, and the server's instructions tell the agent that you accept baselines with
`<storybook> test --update-baselines`.

```json
"args": ["mcp", "--allow-write"]
```

adds `accept_baseline` and `save_story`, and the instructions then ask the agent to ask you
before using either. `run_tests` never writes baselines in either case.

## Tools

The tools, in the order they are listed:

| Tool | Listed | Writes |
| --- | --- | --- |
| `list_components` | always | no |
| `list_stories` | always | no |
| `get_story` | always | no |
| `render` | always | no |
| `render_matrix` | always | no |
| `run_tests` | always | no (evidence images in `outputDir` only) |
| `diff` | always | no |
| `get_logs` | always | no |
| `reload` | with the supervisor | runs your build |
| `open_in_gui` | in builds with a window (`DSB_BUILD_GUI=ON`) | no; opens a window |
| `accept_baseline` | with `--allow-write` | a baseline PNG |
| `save_story` | with `--allow-write` | a story file, with `apply: true` |

### Results and errors

A successful call returns `structuredContent` and a text block with the same JSON, followed by
image blocks (`image/png`, base64) where the tool returns images.

A failed call returns `isError: true` and a text block with a JSON error, but no
`structuredContent`:

```json
{"error": {"code": "invalid_argument",
           "message": "'tone' has no enumerator 'Purple' (one of: Neutral, Info, Success, Warning, Danger)",
           "context": "/tone"}}
```

`code` is `invalid_argument`, `not_found`, `failed_precondition` and the like; `context` points at
the argument at fault. Unknown names suggest the closest one:
`Unknown story 'display-status-badge--nope'; did you mean 'display-status-badge--warning'?`.
Unknown arguments are rejected (`Unknown property 'bogus'`).

Arguments shared by several tools:

- `story`: a story id from `list_stories`, such as `display-status-badge--warning`.
- `args`: an object with the props to change, in the JSON form of
  [Writing components](writing-components.md#member-types). Fields not given keep the story's
  values.
- `mode`: one mode string, such as `light,compact,150`; any axis left out keeps its default.
- `filter`: comma-separated globs on ids and title paths, such as `Display/*` or `*--default`.

### list_components

Lists the components with their docs and story counts.

| Argument | Type | |
| --- | --- | --- |
| `filter` | string | Optional. |

Result: `components`, sorted by id, each with `id`, `title`, `category`, `name`, `doc` and
`storyCount`.

### list_stories

Lists the stories.

| Argument | Type | |
| --- | --- | --- |
| `filter` | string | Optional. |

Result: `stories`, each with `id`, `component`, `name` and `hasPlay`.

### get_story

Describes one story. Read it before rendering with changed args.

| Argument | Type | |
| --- | --- | --- |
| `story` | string | Required. |

Result:

| Field | Content |
| --- | --- |
| `story` | `id`, `component`, `name`, `hasPlay` |
| `path` | `Display/Status badge/Warning` |
| `doc` | the story's docs |
| `component` | the component, as `list_components` returns it |
| `schema` | the JSON Schema of the args, with the story's args as defaults |
| `args` | the story's full args |
| `overrides` | only the args that differ from the props' defaults |
| `snippet` | C++ that draws the component with these args |
| `siblings` | the component's other stories |
| `modes` | the story's test modes |
| `budget` | `maxRenderMs`, `maxVertices`, `maxDrawCommands`, where set |
| `snapshot` | `skip`, `skipReason`, `threshold`, `maxDiffRatio`, `maxDiffPixels`, where set |
| `hasCustomRender` | whether the story has its own render function |

### render

Draws a story and returns its image.

| Argument | Type | |
| --- | --- | --- |
| `story` | string | Required. |
| `args` | object | Props to change. |
| `mode` | string | Default `dark`. |
| `viewport` | string | `phone`, `800x600`, `auto`, ...; replaces the mode's viewport. |
| `state` | array of `hover`, `pressed`, `focus`, `disabled`, `loading`, `error` | Forced states. |
| `background` | string | `surface`, `sunken`, `frame`, `transparent`. |
| `maxImageSize` | integer, 64 to 4096 | The image is scaled down to fit. Default: `mcp.imageMaxSide` of the config (1024). |

Result: `story`, `mode` (canonical), `image` (`width`, `height`), `metrics` (as in
[`shot --metrics`](cli.md#shot)), `logs` (each with `level`, `source`, `message`, `frame`; the
sources are `story`, `imgui-error`, `imgui-assert` and `harness`), `actions` (each with `name`,
`payload`, `frame`, `time`) and `args` (the full args drawn). One image block follows.

### render_matrix

Draws a story in every mode of a matrix and returns one contact sheet with a caption per mode.

| Argument | Type | |
| --- | --- | --- |
| `story` | string | Required. |
| `modes` | array of strings | Mode matrix expressions. Default: the story's test modes, or the default mode when an axis list is given. |
| `themes`, `accents`, `densities`, `locales`, `scales`, `viewports` | arrays of strings | Alternatives added to every expression. |
| `args`, `state`, `background` | | As for `render`. |
| `columns` | integer, 0 to 16 | Columns of the sheet; 0 makes it as square as possible. |
| `maxImageSize` | integer, 64 to 4096 | As for `render`, for the whole sheet. |

`{"story": "actions-button--default", "modes": ["dark,light"], "scales": ["100", "150"]}` draws
four modes. The syntax is in
[Modes and the host adapter](modes-and-host-adapter.md#mode-matrices).

Result: `story`, `cells` (each with `mode` and either `metrics` or `error` with `code`,
`message`, `context`: a mode the story fails in does not stop the others) and `sheet`
(`width`, `height`). One image block follows.

The sheet is at most 16384 pixels wide and high, before `maxImageSize` scales it down, and the
cells are drawn at their full size. A matrix whose images could not fit is refused: as soon as
the images drawn so far cover more than 16384 × 16384 pixels, the call stops with an error,
instead of drawing every mode first.

### run_tests

Runs the smoke and snapshot tests, as `test` does on the command line
(see [Visual testing](visual-testing.md)).

| Argument | Type | |
| --- | --- | --- |
| `filter` | string | Default: all stories. |
| `kinds` | array of `smoke`, `snapshot` | Default: both. |
| `modes` | array of strings | Mode matrix expressions for every story. Default: each story's own test modes, else the project's. |
| `failFast` | boolean | Stop at the first problem. |
| `includePassed` | boolean | Also list passed, skipped and updated cases. Default `false`: only problems. |
| `maxImages` | integer, 0 to 16 | Failure images to attach. Default 4. |

Result: `succeeded`, the counts `total`, `passed`, `failed`, `missing`, `updated`, `skipped`,
`errors`, then `stoppedEarly`, `durationMs` and `cases`. Each case has `story`, `storyPath`,
`mode`, `modeId`, `kind`, `status` (`passed`, `failed`, `missing-baseline`, `updated`,
`skipped`, `error`), `message`, `metrics`, `logs`, `durationMs`, and for snapshots `diff`,
`baselinePath`, `actualPath` and `diffPath`. Image blocks follow for the first failures: baseline,
actual and diff side by side, scaled down to `mcp.imageMaxSide`.

`run_tests` never writes baselines. It leaves evidence images in the output directory, as `test`
does.

### diff

Draws a story as its snapshot test does and compares it with its baseline.

| Argument | Type | |
| --- | --- | --- |
| `story` | string | Required. |
| `mode` | string | Default: the story's first test mode. |

Result:

```json
{
  "story": "display-status-badge--warning",
  "mode": "dark,normal,100",
  "modeId": "dark-normal-100",
  "baselinePath": "/work/dear-story-book/examples/demo/storybook/__snapshots__/display-status-badge--warning/dark-normal-100.png",
  "options": {"threshold": 0.1, "ignoreAntialiasing": true, "maxDiffRatio": 0.0, "maxDiffPixels": 0},
  "diff": {"identical": true, "passed": true, "sizeMismatch": false, "diffPixels": 0,
           "antialiasedPixels": 0, "totalPixels": 7506, "diffRatio": 0.0,
           "diffBounds": {"x": 0, "y": 0, "width": 0, "height": 0}},
  "triptych": {"width": 481, "height": 132}
}
```

One image block follows: baseline, actual and diff side by side, scaled down to
`mcp.imageMaxSide`; `triptych` gives its full size.

### get_logs

Returns what the server logged recently. Clients usually hide a server's stderr, so this is
where refused messages, failing tools, worker crashes and build runs show.

| Argument | Type | |
| --- | --- | --- |
| `limit` | integer, 1 to 1000 | The most recent this many. Default 50. |
| `minLevel` | `trace`, `debug`, `info`, `warn`, `error` | Only entries at this level or above. Default: all. |

Result: `entries`, oldest first, each with `sequence`, `level`, `category` and `message`, and
`dropped`, the number of entries the log no longer holds. The log keeps the last 1000 entries.

```json
{"entries": [{"sequence": 1, "level": "info", "category": "mcp", "message": "Started worker 1 (pid 211353)"}],
 "dropped": 0}
```

With the supervisor, `get_logs` is answered from the supervisor's log, which also collects the
worker's stderr. It therefore still works, and shows what happened, after a worker crashed.

### reload

Runs the project's build and, when it succeeds, restarts the worker on the new program, so that
changed components and new stories show. No arguments. Only listed with the supervisor.

The command is `build.command` from `dearstorybook.json`, run in `build.cwd` with a timeout of
`build.timeoutSec` (see [Command line](cli.md#the-project-config-dearstorybookjson)). The demo's:

```json
"build": {
  "command": ["cmake", "--build", "--preset", "dev-headless", "--target", "demo_storybook"]
}
```

Without a build command, `reload` fails with `failed_precondition` and asks for one.

Result: `built`, `restarted`, `exitCode`, `timedOut`, `durationMs` and `diagnostics`; when the
build failed, also `outputTail`, the last 4 KiB of its output. A failed build is an error result
(`isError: true`) whose text block holds this report, and the running storybook stays:

```json
{"built": false, "restarted": false, "exitCode": 1, "timedOut": false, "durationMs": 5120,
 "diagnostics": [{"file": "src/ui/Badge.cpp", "line": 3, "column": 5, "severity": "error",
                  "message": "boom"}],
 "outputTail": "..."}
```

Each diagnostic has `file`, `line` and `column` where known, `severity` (`error`, `warning` or
`note`) and `message`. At most 100 are returned, errors first. The parser reads:

- GCC and Clang: `file:line:col: error: message` (also `fatal error`, `warning`, `note`);
- MSVC: `file(line,col): error C1234: message`, and linker errors `LNK...`;
- GNU ld `undefined reference to ...` and Apple ld `Undefined symbols`;
- tool lines such as `collect2: error: ...`;
- CMake: `CMake Error at file:line (command):` with the first indented line below it.

Colour escapes in the output are ignored.

A restart lets the old worker finish what it is doing (up to 30 seconds, then it is killed).
Requests it did not answer fail with `-32000` and "The worker was stopped before it answered ...".

On Windows, a build cannot replace an executable that is running, so `reload` cannot relink the
storybook while the server runs.

### open_in_gui

Opens the workbench window on the user's screen at a story, so that the user can look at it and
try it. Only listed when the storybook was built with a window (the `dev` preset), not in the
headless build `.mcp.json` uses.

| Argument | Type | |
| --- | --- | --- |
| `story` | string | Required. |
| `args` | object | Props to change. |
| `mode` | string | The mode to open in. |

The story, mode and args are checked first. Then it starts `<storybook> gui --story ... --mode
... [--args ...]` as a separate process in the server's working directory. Result: `pid`,
`story`, `mode` and `args`.

### accept_baseline

Records how a story looks now in one mode as its baseline. Only with `--allow-write`. It replaces
the old baseline, so use it only for a change that was inspected with `diff` and that the user
wants.

| Argument | Type | |
| --- | --- | --- |
| `story` | string | Required. |
| `mode` | string | Required, so that one call accepts exactly one image. |

Result: `story`, `mode`, `modeId`, `path`, `hadBaseline`, `changed` (an identical image is not
rewritten), `width` and `height`.

### save_story

Turns a story with changed args into a new story of the same component. Only with
`--allow-write`.

| Argument | Type | |
| --- | --- | --- |
| `story` | string | Required. The story to start from; the new story inherits its settings. |
| `name` | string, 1 to 80 bytes | Required. The new story's name; its id must be new to the component. |
| `args` | object | Props to change. |
| `apply` | boolean | Append the code to the component's story file. Default `false`: only return the code. |

Result: `storyId`, `name`, `code` (a `dsb::ExtraStories` block, see
[Writing stories](writing-stories.md#saved-stories)), `file` (the story file), `canApply`,
`blockedReason` (why it cannot be appended, such as a story file outside `storiesDir`) and
`applied`. Rebuild (`reload`) to load the new story.

## Resources

| URI | Type | Content |
| --- | --- | --- |
| `dsb://conventions` | `text/markdown` | The built-in component contract, then your `conventionsFile` under "Project conventions". |
| `dsb://components/{id}` | `text/markdown` | A component's docs, as `<storybook> docs` prints them. |
| `dsb://schema/{id}` | `application/schema+json` | The JSON Schema of a component's args, or of a story's with its args as defaults. |
| `dsb://stories/{id}/image.png` | `image/png` | A story drawn in the default mode, scaled to `mcp.imageMaxSide`. |

`resources/list` lists the conventions and every component's docs, schema and story image (105
resources in the demo). `resources/templates/list` offers the three templates `component-docs`,
`args-schema` and `story-image`. An unknown id is a resource-not-found error.

## Prompts

| Prompt | Arguments | Task |
| --- | --- | --- |
| `new_component` | `name`, `category`, `description` (all required) | Write a new component with its props, `Describe` and stories the way the conventions ask, then look at it and test it. |
| `review_component` | `component` (required) | Review a component against the conventions in every theme and at several scales, and report the problems without changing files. |
| `describe_visual_change` | `filter` (optional) | Compare the stories with their baselines and write a description of what changed and whether it looks intended. |

A missing required argument is a protocol error (`-32602`) that names it.

## The skill

The server offers the same workflows as a skill (the `io.modelcontextprotocol/skills`
extension), for clients that load skills on demand. `skills/list` returns one skill named after
the program in lower case with hyphens (`demo-storybook`), and a manifest of its files with
their sizes and SHA-256 digests:

```text
skill://demo-storybook/SKILL.md
skill://demo-storybook/workflows/new-component.md
skill://demo-storybook/workflows/review-component.md
skill://demo-storybook/workflows/visual-change.md
skill://demo-storybook/reference/modes.md
```

Read them with `resources/read`. They are not part of `resources/list`.

## Logging

- stdout carries protocol messages only.
- The log goes to stderr, one line per entry, such as
  `[info] mcp: Started worker 1 (pid 210878)`, and into the store `get_logs` reads.
- `--log-level` sets the lowest level logged, as for every command.
- The server does not implement `logging/setLevel` and sends no log notifications; use
  `get_logs`.

## Protocol

| Version | How a session works |
| --- | --- |
| `2026-07-28` | Stateless: no `initialize`. Every request carries the version in `params._meta["io.modelcontextprotocol/protocolVersion"]`. `server/discover` returns `supportedVersions`, `capabilities` and `instructions`. |
| `2025-11-25`, `2025-06-18` | `initialize`, then `notifications/initialized`. A client that asks for another version is answered with `2025-11-25`. |

Details:

- Capabilities: `tools` (`listChanged: false`), `resources`, `prompts`, and the extension
  `io.modelcontextprotocol/skills`.
- Server info: name `dearstorybook`, title `<storybook> (DearStorybook)`, the DearStorybook
  version.
- Every result has `resultType: "complete"` and the server info in
  `_meta["io.modelcontextprotocol/serverInfo"]`. List, read and discover results add
  `ttlMs: 0` and `cacheScope: "private"`: the answers change when the storybook is rebuilt.
- `ping` is answered. `notifications/cancelled` is accepted and ignored: requests are not
  cancelled.
- Messages must be single JSON-RPC objects on one line of at most 8 MiB. A longer line is
  discarded with an error.

| Error | Code |
| --- | --- |
| Parse error (not JSON) | `-32700` |
| Invalid request; batches (JSON arrays) are not supported | `-32600` |
| Unknown method | `-32601` |
| Invalid params: unknown tool or prompt, missing prompt argument; unknown resource in the stateless version | `-32602` |
| Unknown resource (legacy versions) | `-32002` |
| Unsupported protocol version in `_meta`; `data` has `supported` and `requested` | `-32022` |
| The worker crashed, was stopped or could not be started | `-32000` |

Tool failures are not protocol errors: they are results with `isError: true` (see
[Results and errors](#results-and-errors)).
