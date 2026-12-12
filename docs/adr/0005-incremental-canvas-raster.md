# ADR 0005: The live canvas rasterizes only what changed

## Status

Accepted (2026-12-12). Implemented in `dsb_render` (`SoftwareRenderer::RenderWithin`),
`dsb_harness` (`PrimitiveLog`, `SessionCapture`, `StorySession::CaptureDamage`,
`SessionConfig::incremental_capture`) and `dsb_app_ui` (`CanvasTexture` uploads only the changed
rectangle), measured with `dsb_canvas_bench` (see Consequences).

## Context

The GUI canvas shows the software renderer's image ([ADR 0001](0001-software-rasterizer.md),
[ADR 0004](0004-story-context-isolation.md)), so that at density 1 it shows the pixels the tests
compare. A session keeps its last capture while the next frame would rasterize the same thing
(`CaptureKey`), so an idle story costs nothing. But as soon as anything changes, a hover colour, a
caret, a spinner, the whole canvas is rasterized again and the whole texture is uploaded again.

A user of the workbench saw the frame rate drop while moving the mouse over a story with
controls. Measured with a story of many controls on a 1366x1120 canvas: 22 ms per capture in a
Debug build at density 1 and 87 ms at density 2 (a high-density display); 5 and 22 ms in a
release build. The story's own frame took under 0.3 ms. Stories without hoverable controls never
re-rasterize, which is why only some stories felt slow.

## Decision

The canvas keeps rasterizing in software, but only the part of the image that can have changed.

- **Damage.** Between the frame a capture was rasterized from and the next one, the session
  compares the two as sequences of primitives (`PrimitiveLog`): every triangle of every draw
  command the renderer would draw, with its three vertices, its texture and its clip rectangle,
  in drawing order, compared byte for byte position by position. The damage is the union of the
  bounding boxes, in target pixels, cut to the clip rectangle and grown by one pixel, of every
  primitive that differs from the one at the same position in the other frame, taken in both
  frames, and of every primitive one frame has beyond the other's length. A pixel outside it is
  covered, in either frame, only by primitives equal to their counterpart at the same position, so
  both frames cover it with the same primitives in the same order and it blends to the same value.
  Something appearing on top (a tooltip, a popup) is drawn last and stays small; something
  inserted early shifts every later position and costs a larger rectangle, never a wrong pixel.
  Frames that differ only in their draw commands but not in their primitives keep the picture and
  its version.
- **Everything else is a full capture**, as today: the first capture, another texture
  generation, another display rectangle, scale, background or transparency, a transparent
  background (the image is unpremultiplied after rendering). `SessionConfig::incremental_capture`
  set to false rasterizes every changed frame whole, which the equality test compares against.
- **Rendering under a limit.** `SoftwareRenderer::RenderWithin` takes a limit rectangle in target
  pixels and intersects every command's scissor with it; what it counts (skipped callbacks,
  unknown textures, malformed commands) does not depend on the limit. The session resets the damaged
  rectangle of its previous capture to the background and renders the new frame over it under
  that limit. Inside the limit every pixel is computed exactly as in a full render; outside it
  the previous pixels stay, and by the argument above they are the new frame's too. A test holds
  this: for demo stories stepped with a moving mouse, every incremental capture equals a full
  capture of the same frame, byte for byte, at density 1 and 2.
- **Upload.** The session reports the rectangle a capture changed and the version it changed from
  (`CaptureDamage`), and `CanvasTexture` copies and queues only that rectangle
  (`ImTextureDataQueueUpload`) when it shows that version. A full capture reports the whole image
  and version 0.
- **No GPU path.** Drawing the story's draw data with the OpenGL backend in the GUI was
  considered and rejected for now (see below).

## Consequences

- Hovering a button re-rasterizes and uploads a button-sized rectangle instead of the canvas; a
  spinner only its own box. `dsb_canvas_bench` (Debug build, laptop viewport 1366x768, a mouse
  sweeping the canvas for 240 frames) measured, per re-rasterized frame:

  | Story | Density | Capture median before | after | Upload px/frame before | after |
  | --- | --- | --- | --- | --- | --- |
  | `actions-button--all-variants` | 1x | 3.41 ms | 0.23 ms | 43,712 | 253 |
  | `actions-button--all-variants` | 2x | 13.58 ms | 0.60 ms | 174,848 | 983 |
  | `actions-button--loading` (spinner) | 2x | 10.35 ms | 0.08 ms | 4,196,352 | 815 |
  | `feedback-progress-bar--indeterminate` | 2x | 10.49 ms | 0.22 ms | 4,196,352 | 72,262 |
  | `data-data-table--selectable` | 2x | 15.76 ms | 0.34 ms | 139,878 | 61 |
  | `inputs-calendar--all-sizes` | 2x | 12.94 ms | 0.80 ms | 734,362 | 40,280 |
  | `data-data-table--striped-compact` | 2x | 17.39 ms | 8.68 ms | 244,787 | 20,414 |

  The striped table is the slowest case: a hovered row shifts the primitives after it, so the
  rectangle reaches to the end of the table. Every story measured is under 9 ms at density 2.
- The equality test (`demo_capture_damage_test`) steps five demo stories with a sweeping mouse
  at density 1 and 2 in an incremental and a whole-capture session: every capture is equal byte
  for byte, and outside the reported rectangle the picture is the one before.
- The canvas still shows exactly the snapshot renderer's pixels, at every density, and the tests
  and the CLI are unchanged: they render one frame, a full capture.
- The session keeps the previous frame's primitives next to its `CaptureKey` bytes: memory
  proportional to the vertex count of one frame, about three times its vertex bytes.
- `StorySession::CaptureStats` counts what the last rasterization drew, which is only the changed
  part when that was all it redrew.
- A story that redraws everything every frame (an animation across the canvas) gets no faster;
  the full capture remains its cost.

## Alternatives considered

- **GPU drawing of the live canvas** (the story's `ImDrawData` through the OpenGL 3 backend in the
  workbench's GL context): the fastest, but the canvas would no longer show the tested pixels,
  which is the point of ADR 0001 and 0004; the story's textures would need a second GL backend
  instance per session; and the path cannot run in the headless CI that tests everything else.
- **Optimizing the rasterizer in Debug builds only:** helps by about four times, but a release
  build at density 2 still takes 22 ms on a large canvas; it can be added later independently.
- **Rasterizing on a worker thread:** keeps the frame rate but shows stale pictures, and sessions
  are single-threaded by design (ADR 0004).
- **Comparing images instead of primitives** (render fully, upload only the changed rows): saves
  the upload, not the rasterization, which is the larger cost.
