# ADR 0004: Every story runs in its own ImGui context

## Status

Accepted. Implemented in `dsb_harness` (`StorySession`, `src/harness/imgui_context_scope.*`,
`src/harness/story_context.*`) and `dsb_app_ui` (`StoryHost`, `CanvasTexture`, `CanvasInput`) for
version 0.1.0.

## Context

A story is drawn in a *mode*: theme, accent, density, locale, scale and viewport. The host
adapter applies the mode with `ApplyMode`, which typically sets the ImGui style and often global
state of the component library (a theme struct with font pointers), and `LoadFonts` adds the
host's fonts to the atlas.

The GUI workbench has a look of its own and draws stories in the middle of its own frame. If a
story ran in the workbench's ImGui context, `ApplyMode` would restyle the workbench, the story's
scale would scale the workbench, IDs could collide with the workbench's widgets, a failed
`IM_ASSERT` would end the workbench, and the canvas, drawn by OpenGL, would differ from the
snapshots.

Tests have a related need: a render must not depend on what was rendered before it.

## Decision

Each `harness::StorySession` owns a private `ImGuiContext`:

- The context has its own font atlas and a headless set-up: no ini or log file, no cursor blink,
  no software cursor, keyboard navigation on, the mouse off-screen until input says otherwise.
  Recoverable ImGui usage errors (`IM_ASSERT_USER_ERROR`) go to the session's `LogCapture` as
  warnings instead of asserting or opening error tooltips.
- The context is current only while the session draws. A guard restores whatever context was
  current before, so a session can run inside another context's frame.
- The host adapter's `LoadFonts` and `ApplyMode` run in the new context before the software
  renderer is attached as its backend. Since adapters keep mode state in globals, a session
  applies its mode again before a frame whenever the adapter last applied a mode in a different
  context.
- One-shot renders (`harness::RenderStory`, used by `shot`, `test`, `diff` and the MCP tools)
  create a fresh session every time, so the same request gives the same image whatever ran before.
- A failed `IM_ASSERT` (with the bundled ImGui) throws out of ImGui through the replaceable assert
  handler, is caught, and ends only the frame with an error naming the expression, file and line;
  the context is discarded and the next frame starts a new one. An exception from the story is
  logged and fails the frame after the frame completes. ImGui stacks the story leaves unbalanced
  are repaired, each with a warning.

The GUI canvas shows such a session:

- `StoryHost` opens the selected story through `WorkbenchService::OpenSession` and steps it once
  per workbench frame. `CanvasInput` maps the workbench's input into canvas pixels: mouse moves
  while the canvas is hovered; buttons, wheel, keys and text while it has focus. Losing focus
  releases every key and button the story still holds.
- After each frame the session's capture, rasterized by the software renderer, is copied by
  `CanvasTexture` into a user `ImTextureData` of the workbench's context
  (`ImGui::RegisterUserTexture`), with a whole-rectangle upload request. A size change creates a
  new texture and retires the old one until the backend reports it destroyed.
- To stay sharp when zoomed in or on a high-density display, the canvas asks for a pixel density
  of zoom times the display's framebuffer scale, between 1 and 4 and within 8 million pixels.
  Layout, input coordinates and metrics stay in canvas pixels. Snapshots and the CLI always use
  density 1.
- A failed frame stops the stepping. The canvas keeps the last good picture and shows the error
  with a "Restart story" button.

## Consequences

- The workbench and the story never share style, fonts, scale or IDs. Switching the story's theme
  leaves the workbench alone, and the workbench's theme never reaches a story.
- The story's clipboard, mouse cursor and wish for typing stay in its context too. The live
  canvas passes on only what the user asks for, after a frame that did not fail: the cursor over
  the picture (one the platform cannot show becomes the arrow); while the story has the keys, a
  text it copied or cut in a frame with a user activation (a click, Enter, Space, or a copy or
  cut chord), so a story never writes the system's clipboard by itself; and typing for a field
  of it that waits. A story never reads the system's clipboard; headless runs pass on nothing.
- The canvas uses the snapshot renderer. At density 1 it shows the same pixels as `shot` and
  `test`; exact viewport sizes and pixel zoom come for free.
- In the GUI, a failed `IM_ASSERT` in a story shows an error card instead of ending the program.
- The Docs panel can render story thumbnails in short-lived sessions between two frames of the
  canvas story. Re-applying the mode is what makes that safe: before it, a thumbnail's
  `ApplyMode` left the demo adapter's font pointers aimed at a freed atlas.
- Every session builds its own font atlas, and every one-shot render builds one again. That cost
  lands in the first frame, which is why the reported render time is the median over the frames.
- At zoom levels above 100% or on high-density displays the canvas renders at a higher density
  than the baselines, so its pixels differ from them while the layout does not.
- Rasterizing the whole canvas for every changed frame made hover and animations slow, at high
  density above all; [ADR 0005](0005-incremental-canvas-raster.md) redraws only the changed part,
  with the same pixels.
- Adapters must tolerate `ApplyMode` being called again for the same context and contexts coming
  and going. Global state they keep must be derivable from `ApplyMode` alone.
- ImGui's current context and the assert hook are process-wide. Sessions belong to one thread
  and take turns; they cannot render in parallel threads.
- Isolation covers style, IDs, `IM_ASSERT` and exceptions, not memory errors: a segmentation fault
  in story code still ends the process (only the MCP server survives it, see
  [ADR 0003](0003-mcp-supervisor.md)). With a consumer-supplied ImGui (`DSB_IMGUI_TARGET`) there is
  no assert hook, and a failed `IM_ASSERT` ends the process.

The adapter's side of this contract is described in
[modes-and-host-adapter.md](../modes-and-host-adapter.md).

## Alternatives considered

- **Drawing the story inside the workbench's context**: `ApplyMode` would restyle the workbench,
  IDs would collide, and the canvas would differ from the snapshots.
- **A separate story context drawn by the GPU into an OpenGL framebuffer**: faster, but not the
  snapshot renderer, so the canvas would no longer show what the tests compare. Not implemented;
  `StoryHost` and `CanvasTexture` would hide such a change from the panels.
- **Recreating the canvas texture for every new picture**, or **a raw OpenGL texture updated with
  `glTexSubImage2D`** in the platform shell: the plan's fallbacks in case streaming a user
  `ImTextureData` through ImGui's texture protocol did not work. The UI tests showed that it does
  with real OpenGL (on SDL's offscreen driver, read back with `glGetTexImage`), so neither fallback
  was needed.
