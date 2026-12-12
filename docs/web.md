# The workbench in the browser

The workbench also runs as a web page: the same panels, controls and canvas, compiled to
WebAssembly with [Emscripten](https://emscripten.org) and drawn with WebGL 2. Share a link to a
story, show a component library to someone without a build environment, or browse the stories on
a machine without a C++ toolchain.

## Build it

The only prerequisite is [Docker](https://docs.docker.com/get-docker/) (on Linux, as a user in
the `docker` group). Emscripten runs inside the official `emscripten/emsdk` image, so nothing is
installed on the machine. From the repository root:

```sh
tools/build-web.sh
```

The first run downloads the image (2.4 GB once unpacked) and the pinned dependencies, and builds
them; that takes several minutes. Later runs only rebuild what changed. The page is written to
`build/emscripten/web/`:

```text
build/emscripten/web/demo_storybook.html
build/emscripten/web/demo_storybook.js
build/emscripten/web/demo_storybook.wasm
```

Together they are about 6 MB, nearly all of it the `.wasm` file. The script is written in bash,
for Linux, macOS and WSL 2 on Windows; so far it has been used on Linux. Its options:

| Option or variable | Effect |
|--------------------|--------|
| `--serve [PORT]` | After the build, serve the page on `http://localhost:PORT` (default 8080) until Ctrl+C |
| `--lan` | With `--serve`: serve it to the local network as well, and print the addresses to open |
| `--fresh` | Configure from scratch: deletes `build/emscripten` first |
| `DSB_EMSDK_IMAGE` | Another Emscripten image; the default is `emscripten/emsdk:7.0.2`, pinned by digest |
| `DSB_WEB_MEMORY` | Memory limit of the build container (default `6g`) |
| `DSB_WEB_JOBS` | Parallel compile jobs (default 4) |

## Open it

Browsers do not run WebAssembly from `file://` pages, so the directory has to be served over
HTTP. The script can do that with the same image, bound to this machine only:

```sh
tools/build-web.sh --serve          # then open http://localhost:8080/demo_storybook.html
```

### On a phone

A phone cannot open `localhost`: it needs this machine's address on the local network. Serve the
page there as well with `--lan`, which prints the addresses to open:

```sh
tools/build-web.sh --serve --lan    # e.g. http://192.168.1.20:8080/demo_storybook.html
```

The phone and the computer must be on the same network. While the page is served this way,
anyone on that network can read it: it is plain HTTP without a password, so stop it with Ctrl+C
when done, and do not use `--lan` on a network you do not trust. If the phone cannot connect, a
firewall on the computer may be blocking the port. Plain HTTP also lacks a few browser features
that need a secure origin; copying still works, see below.

On a narrow screen the workbench shows one view at a time instead of docked panels: Stories,
Canvas, Controls and Docs in a bar along the bottom, and the other panels (Code, Actions, Logs)
behind "More". A story picked in Stories opens on the Canvas. The bar along the top names the
open story (tap it for the story list) and holds three buttons: the mode sheet, which picks the
story's theme, accent, density, scale, viewport and background and the workbench's appearance
and size; restarting the story; and the command palette. Windows narrower than 960 pixels
(or lower than 560 with a finger, such as a phone held sideways) get this layout, on the
desktop too, as the docked panels would leave the canvas only a strip; the docked layout comes
back as it was when the window widens. While a text field takes typing, the layout stays as it
is: a tablet held sideways keeps its docked panels when the keyboard takes half the height.

Once a finger has been used, everything it taps grows to at least 44 pixels: story rows,
buttons, fields and the rows of the sheets; scrollbars thin to an indicator, as the finger drags
the content itself. The first tap still lands where it was aimed: the workbench grows after it.
A mouse moved a second or more after the last touch sizes it back.

On the canvas, two fingers zoom around the point between them and move the story with them;
one finger beside the story moves it (the mouse does the same with its left button there, or
its middle button anywhere), and a double tap beside it switches between the fitted and the
actual size. One finger on the story is the story's own input, as a mouse click is: a tap
beside it gives the input back.

A tap on a text field opens the phone's keyboard, on a field of the story on the canvas too; a
swipe that starts on one scrolls without opening it, and a tap elsewhere lets it go. The page
does this with an invisible text input that takes the focus while it handles the tap, the only
moment a phone allows it, and forwards what is typed to the workbench, predictive text included:
a word the keyboard composes shows while it is composed, and its correction replaces it; a tap
that moves the caret leaves it as typed.

The workbench's Copy buttons put their text on the system's clipboard. Where the browser does
not allow a program to copy by itself (Safari often, and every browser on a page served over
plain HTTP, as `--lan` serves it), a sheet shows the text with a Copy button of the page's own,
which the browser accepts because it is tapped. Ctrl+V (Cmd+V on a Mac) in a text field of the
workbench, or of the story on the canvas, pastes what the system's clipboard holds: the page has
the browser paste into the same invisible input and forwards the text. Line breaks stay in a
field of the workbench that takes several lines. Anywhere else they become spaces: in a one-line
field, as in the native workbench, and in a story's field of several lines as well. What a
story copies or cuts while it has the keyboard reaches the system's clipboard when the user asked for it, with a copy or cut shortcut or with a
click, Enter or Space on the story's own Copy button (see
[ADR 0004](adr/0004-story-context-isolation.md)).

In Docs, a table keeps the width its cells need: no word breaks, and a cell's text wraps only
past 320 pixels. A table wider than the screen scrolls sideways on its own, under a thin
scrollbar, while the text around it keeps the screen's width; on a wide page its columns
share the width as before. The props table works the same way.

### Other servers

Any static file server works as well, for example `python3 -m http.server -d build/emscripten/web
8080`. The page needs a browser with WebGL 2 and WebAssembly exception handling: a current
Firefox, Chrome, Edge or Safari. If something is missing, the page says what, instead of staying
blank.

## Check it on an emulated phone

`tools/check-web-mobile.sh` opens the built page in Chromium emulating a Pixel 7 (412 x 915 CSS
pixels, device pixel ratio 2.625, touch) and checks that the workbench runs there: no problem
screen, frames drawn, a story open, and a canvas that fills the screen at the device's full
resolution. Then it uses a finger: a swipe up the story list must scroll it without opening a
story, two fingers must zoom the canvas, Copy in the Code view must reach the clipboard, and a
tap on the search box must open the keyboard and what is typed must arrive. Like the build, it
runs in a Docker image pinned by digest (`mcr.microsoft.com/playwright`, with a software
renderer for WebGL 2) and needs nothing else; the first run downloads the image and the
matching `playwright-core` package.

```sh
tools/build-web.sh && tools/check-web-mobile.sh
```

It writes a screenshot and what the page reported for each phone into
`build/emscripten/mobile-check/`, and exits with 1 when a check fails. It is not part of `ctest`:
it needs Docker and, once, the network. `DSB_PLAYWRIGHT_IMAGE` picks another image (its
Playwright release must match the script's `PLAYWRIGHT_VERSION`), `DSB_MOBILE_CHECK_MEMORY` the
container's memory limit (default `3g`).

The check reads the workbench through `Module.dsbState()`, which the page offers to any script:
an object with the layout (`desktop` or `compact`) and the view the compact layout shows, the
open story and its mode, whether a text field waits for typing, what a finger last scrolled, the
frames drawn and the content scale. The check taps, swipes and pinches through the browser's
own touch events and expects each to do what it would on a phone. An emulated phone is not a
phone: how a real browser delivers touches, opens its keyboard and limits memory still needs a
device.

## Links

The page's address chooses what it opens, the way `gui --story ... --mode ... --args ...` does on
the command line:

```text
http://localhost:8080/demo_storybook.html?story=actions-button--danger&mode=light,compact
http://localhost:8080/demo_storybook.html?story=actions-button--default&args={"label":"Send"}
```

`story` is a story id, `mode` a mode as the CLI's `--mode` takes it, and `args` a JSON object of
props (percent-encode it where the browser does not). In the browser, the **Link** section of the
Code panel gives the URL of the story as it is on screen, with the props you changed, ready to
paste into a chat or a bug report. A story, mode or args the storybook does not have stops the
page with the same message the command line prints.

## What the page can do

Everything in the workbench window works, with these differences:

- **Settings are kept in the browser.** The open story, mode, theme, favourites and panel layout
  are saved to the page's `localStorage` whenever the page is hidden or closed, and restored on
  the next visit. Clearing the site's data resets them.
- **No files are written.** "Save as story" shows the code to copy; it cannot append it to the
  story file, which is not on the page's machine.
- **No command line.** `list`, `schema`, `docs`, `shot`, `test` and `mcp` need the native
  program. Snapshot tests and baselines stay a native, CI-side affair.
- **One thread.** The canvas is drawn by the same software rasterizer as natively, on the page's
  only thread, so very large viewports render more slowly than in the native workbench.

## Your own storybook

`dsb_add_storybook` builds a page instead of a program when the build targets Emscripten (see
`cmake/DsbWeb.cmake`): `<name>.html`, `.js` and `.wasm` in `${CMAKE_BINARY_DIR}/web`. It embeds
the storybook's `CONFIG` file as `/storybook/<file name>` in the page's in-memory file system and
uses the page template `cmake/web/shell.html`. The tests and the `<name>_update_baselines` target
are left out. Copy the `web` directory to any static host to publish the page.

Use `cmake/toolchains/emscripten.cmake` (the `emscripten` preset does), or give a toolchain of
your own the same flags:

- `-fwasm-exceptions` for every C++ translation unit and for the link. DearStorybook reports a
  failing story by catching an exception, and Emscripten does not catch them otherwise;
  `dsb_add_storybook` warns when the flag is missing.
- `-ffile-prefix-map=<build tree>/= -ffile-prefix-map=<source tree>/=` for C and C++, so that
  the file names in assertions and in each story's source location are relative. Without it the
  page carries the build machine's absolute paths to whoever opens it.

The GUI must be on (`DSB_BUILD_GUI`, the default); tests are usually off.

## Without Docker

With an [emsdk](https://emscripten.org/docs/getting_started/downloads.html) of your own,
activated in the shell (`source <emsdk>/emsdk_env.sh`), the preset works directly:

```sh
cmake --preset emscripten
cmake --build --preset emscripten
```

The toolchain file finds Emscripten through `EMSDK`, `EMSCRIPTEN` or `emcc` on the `PATH`, and
says so when it finds none. The web build is made and checked with Emscripten 7.0.2; other
versions may need changes.

## How it works

A browser page must give control back to the browser between frames, so the shell's native loop,
which blocks while it waits for input, cannot run there. In the browser, `RunPlatformApp` opens
the window and starts a loop that the browser calls once per display refresh
(`emscripten_set_main_loop_arg`, at the rate of `requestAnimationFrame`), then returns. Each call
is one `MainLoop::Refresh`: it handles the input that arrived and renders a frame when the
`FramePacer` says one is due, so an idle page costs next to nothing, as an idle window does. A
running story wants every frame, as it may animate, but only while the canvas is on screen:
behind another view of the compact layout, or another tab, it waits for input like the rest.
The workbench, its service and the shell are owned by that loop, because the functions that
created them have returned by the time it runs.

The rest is the native code: SDL3 with its Emscripten backend creates the canvas (filling the
page) and a WebGL 2 context, Dear ImGui's OpenGL 3 backend draws with GLSL ES 3.00, and the
workbench reads its config from the in-memory file system, where the build embedded it. The
page has no other files: settings go to `localStorage` through a small storage interface
(`src/app_ui/settings_storage.h`) that natively writes files.

## Updating Emscripten

The image is pinned in `tools/build-web.sh` by tag and digest, so every machine builds with the
same compiler. To move to a newer release, pull it, take its digest from
`docker image inspect --format '{{index .RepoDigests 0}}' emscripten/emsdk:<version>`, set both in
`DEFAULT_IMAGE`, build with `--fresh`, and check the page in a browser. Each image gets its own
copy of Emscripten's cache under `build/emscripten-cache/`.
