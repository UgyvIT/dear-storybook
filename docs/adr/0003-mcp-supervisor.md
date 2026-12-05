# ADR 0003: The MCP server runs as a supervisor over a worker process

## Status

Accepted. Implemented in `dsb_mcp` (`include/dsb/mcp/supervisor.h`, `src/mcp/supervisor.cpp`),
`dsb_mcp_tools` (`reload`, `RegisterSupervisorTools`) and `src/cli/cmd_mcp.cpp` for version
0.1.0. The Windows part of the plan (a shadow-copy launch) is not implemented.

## Context

An MCP client starts the server as a child process and talks to it over stdin and stdout for as
long as the session lasts. Two things break that session for a storybook:

- **Crashes.** Stories are C++ compiled into the server. A segmentation fault, an `abort()`, or a
  failed `IM_ASSERT` with a consumer-supplied ImGui ends the process, and the client loses the
  tools until someone restarts the server.
- **Rebuilds.** An agent's loop is: change a component, rebuild, render, compare. New code needs
  a new process. Asking the user to restart the server after every change interrupts the loop.

Clients also tend to hide a server's stderr, so the log of a crashed server is easily lost.

## Decision

`<storybook> mcp` starts as a supervisor by default:

- It runs its own executable as `mcp --worker` in the same working directory, passing on
  `--allow-write`, `--config`, `--snapshots` and `--log-level`. The worker is a normal in-process
  MCP server with all the storybook's tools.
- It forwards newline-delimited JSON-RPC lines unchanged in both directions. `mcp::PeekLine`
  reads just enough of each line (kind, ID, method, tool name) to route it, without building
  large payloads such as images. Replies are matched to requests by ID and worker generation, so
  a dead worker's late output never answers a request sent to its successor.
- It serves two tools itself, registered by `mcp_tools::RegisterSupervisorTools`:
  - `reload` runs `build.command` from `dearstorybook.json` (in `build.cwd`, by default the
    project root, for at most `build.timeoutSec`, default 600 s) and parses the compiler and linker
    diagnostics. A failed build returns an error result with the diagnostics, the exit code and
    the end of the output, and the old worker keeps running. A successful build restarts the
    worker: its stdin is closed, it may answer what it was sent, it is killed after 30 s, and a
    new worker starts and first receives the client's cached `initialize` and `initialized`, so a
    legacy session carries on.
  - `get_logs` reads the supervisor's own log. The worker's stderr is relayed into it line by
    line, keeping each line's level and category; other lines (a crash message, sanitizer output)
    become warnings of category `worker`. The log therefore covers every worker and survives
    their crashes.
- Because `tools/list` goes to the worker, the worker lists `reload` when it runs supervised,
  with a handler that refuses should a call ever reach it.
- When the worker exits on its own, every request it left unanswered gets JSON-RPC error -32000
  with the exit code and the last 20 lines of its stderr. The next message starts a new worker.
- Lines that are not JSON-RPC messages are answered by the supervisor's own `mcp::Server`, so
  garbage never costs a worker.

`mcp --no-supervisor` serves in process: no `reload`, and a crash ends the server. `mcp` falls back
to that mode, with a warning, when the program cannot determine its own executable path.

The generic part, `mcp::Supervisor`, knows only a `ProcessSpec` for the worker and the tools added
to it; the storybook specifics live in `dsb_mcp_tools` and the CLI.

## Consequences

- A crashing story costs the client one -32000 reply, with the reason, instead of the session.
- An agent can change C++ code, call `reload`, and render the result in the same session. When
  the build fails, the diagnostics (file, line, column, severity, message) tell it what to fix.
- `get_logs` shows what happened before a crash or a reload.
- Two processes run the same program; the supervisor mostly waits.
- `reload` replaces only the worker. Changes to code that runs in the supervisor itself (the
  supervisor, its two tools, its replies to malformed lines) take effect only when the client
  restarts the server.
- `reload` blocks: tools served by the supervisor run on its reading thread, so the client's next
  messages wait until the build and the restart are done.
- `reload` runs whatever `build.command` the project config names. The config is trusted input,
  like a build script.
- The server keeps no session state, so a new worker loses nothing but the legacy
  `initialize`, which is replayed.
- On Windows a running executable cannot be overwritten. While the supervisor and its worker run
  the program, the link step of `reload` fails there. The plan's remedy, running the supervisor
  from a shadow copy of the executable, is not implemented; it needs a Windows machine to write
  and test.
- The supervisor tests run against a stand-in worker that can crash, stall and hang
  (`tests/unit/mcp/fake_worker.cpp`); `tests/mcp/mcp_stdio_test.py` drives the real binary with a
  succeeding and a failing build.

How clients configure and use the server: [mcp.md](../mcp.md).

## Alternatives considered

- **Only an in-process server.** Simplest, but a crash ends the session and there is no
  `reload`. It remains available as `--no-supervisor` and is what the worker runs.
- **In-process reload through shared libraries** (stories as a plugin), which the original
  specification leaves to a later phase. It is not implemented; the supervisor gives a
  rebuild-and-restart loop without unloading code from a running process.
- **The server re-executing itself after a build**: on Windows there is no `exec` that keeps the
  process and its stdio, so the session would be lost; a crash would still end the session.
- **Listing `reload` everywhere and failing without a supervisor**, as the plan had it: a tool
  that can only fail misleads a model more than a missing one. Unsupervised servers do not list
  it, just as `open_in_gui` is not listed without a GUI build and the write tools are not listed
  without `--allow-write`.
