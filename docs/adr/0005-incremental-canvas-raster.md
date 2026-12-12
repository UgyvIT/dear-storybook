# ADR 0005: The live canvas rasterizes only what changed

## Status

Proposed. To be implemented in `dsb_render` (a damage limit for `SoftwareRenderer::Render`),
`dsb_harness` (`StorySession` computes the damage between two captures) and `dsb_app_ui`
(`CanvasTexture` uploads only the damaged rectangle), with `dsb_canvas_bench` measuring it.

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
  compares the two as sequences of primitives: every triangle of every draw command, resolved to
  its three vertices, its texture and its clip rectangle, in drawing order. Where the sequences
  agree primitive by primitive, a pixel covered only by agreeing primitives is drawn by the same
  primitives in the same order and blends to the same value. So the damage is the bounding box,
  in target pixels and cut to the clip rectangle, of every primitive that differs, taken in both
  frames, grown by one pixel. Once the two sequences differ in length or alignment, every
  primitive from the first difference to the end of both counts as differing: something appearing
  on top (a tooltip, a popup) is drawn last and stays small.
- **Everything else is a full capture**, as today: the first capture, another texture
  generation, another display rectangle, scale, background or transparency, a transparent
  background (the image is unpremultiplied after rendering), or damage covering most of the image.
- **Rendering under a limit.** `SoftwareRenderer::Render` takes an optional limit rectangle in
  target pixels and intersects every command's scissor with it. The session resets the damaged
  rectangle of its previous capture to the background and renders the new frame over it under
  that limit. Inside the limit every pixel is computed exactly as in a full render; outside it
  the previous pixels stay, and by the argument above they are the new frame's too. A test holds
  this: for demo stories stepped with a moving mouse, every incremental capture equals a full
  capture of the same frame, byte for byte, at density 1 and 2.
- **Upload.** The session reports the rectangle a capture changed (`CaptureDamage`), and
  `CanvasTexture` copies and queues only that rectangle (`ImTextureDataQueueUpload`). A full
  capture reports the whole image.
- **No GPU path.** Drawing the story's draw data with the OpenGL backend in the GUI was
  considered and rejected for now (see below).

## Consequences

- Hovering a button re-rasterizes and uploads a button-sized rectangle instead of the canvas; a
  spinner only its own box. `dsb_canvas_bench` prints the capture time and uploaded pixels per
  story at density 1 and 2, before and after.
- The canvas still shows exactly the snapshot renderer's pixels, at every density, and the tests
  and the CLI are unchanged: they render one frame, a full capture.
- The session keeps the previous frame's primitives (it already keeps its bytes for
  `CaptureKey`): memory proportional to the vertex count of one frame.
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
