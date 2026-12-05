# ADR 0001: A software rasterizer for story images

## Status

Accepted. Implemented in `dsb_render` (`include/dsb/render/software_renderer.h`,
`src/render/`) for version 0.1.0.

## Context

Snapshot tests, the `shot` and `test` commands and the MCP server must turn a story into an image
without a GPU, a display or a window: in CI, on headless machines, and inside an MCP server that
an editor starts in the background. The images are compared with committed baselines, so the same
story must give the same pixels on every run and, by design, on every machine.

GPU output depends on the driver and the vendor, and reading it back needs a context and usually
a display. Software OpenGL implementations (Mesa llvmpipe, SwiftShader) are heavy dependencies,
change their output between versions, need EGL or OSMesa, and are not available in the same form
on Windows, macOS and the web.

What Dear ImGui hands a renderer is small: `ImDrawData`, lists of textured, vertex-coloured
triangles with clip rectangles, plus (since 1.92) a texture protocol in which the backend
acknowledges `ImTextureData` create, update and destroy requests.

## Decision

DearStorybook rasterizes `ImDrawData` itself. `render::SoftwareRenderer` is a regular ImGui
renderer backend that draws into a `dsb::Image`:

- It declares `ImGuiBackendFlags_RendererHasTextures` and `RendererHasVtxOffset`, and a fixed
  maximum texture size, so the font atlas layout does not depend on the hardware.
- It implements the texture protocol by reading `ImTextureData` pixels in place (RGBA32 or
  Alpha8), with sequential texture IDs that are the same in every run.
- Vertex positions become 24.8 fixed point. Coverage uses 64-bit integer edge functions, the
  top-left fill rule and pixel-centre sampling. Clip rectangles are truncated the way the OpenGL 3
  backend computes its scissor.
- Texture coordinates and colours are interpolated with plane equations anchored at the
  triangle's first vertex, in a fixed order, compiled without floating-point contraction.
- Sampling is bilinear with clamp to edge and 8-bit weights, in integers. Modulation and blending
  are integer arithmetic equal to the OpenGL 3 backend's
  `glBlendFuncSeparate(SRC_ALPHA, ONE_MINUS_SRC_ALPHA, ONE, ONE_MINUS_SRC_ALPHA)`.
- Axis-aligned rectangles (glyphs, frames, images) take a fast path that produces the same
  pixels as the triangle path. Their plane equations are compared, not assumed; a rectangle the
  fast path cannot reproduce exactly falls back to triangles.
- User draw callbacks cannot run in software and are skipped; draw commands with unknown textures
  or indices outside their buffers are skipped. All three are counted in `RenderStats`.

The rasterizer is one half of the determinism design. The other half is the Dear ImGui build
with portable math and strict floating point (decision D5 in the
[design](../design.md#3-key-decisions)). Both are described in
[determinism.md](../determinism.md).

## Consequences

- The CLI, the tests and the MCP server need no GPU, display or SDL. The `dev-headless` preset
  builds without SDL at all.
- The GUI canvas shows images from the same renderer, so what a developer sees is what the tests
  compare ([ADR 0004](0004-story-context-isolation.md)).
- The whole workbench can be drawn headlessly as well, which gives every panel golden-image tests
  and powers the hidden `screenshot-ui` command.
- Rendering costs CPU time. With the fast path, a 1280x800 frame of text and buttons took 9.3 ms
  in a Debug build instead of 48.9 ms. The GUI limits how densely it renders a zoomed canvas.
- Stories that draw through custom callbacks (for example their own OpenGL calls), or that pass
  raw GPU texture IDs to `ImGui::Image`, show nothing for those parts. The metrics report the
  skipped callbacks and unknown textures.
- Baselines record this renderer's output. A given GPU may rasterize or filter edges slightly
  differently, so a baseline is not a screenshot of any particular GPU.
- The project maintains its own rasterizer (about 1 100 lines) and must follow changes to ImGui's
  backend protocol. The ImGui version is pinned by URL and SHA-256.
- Identical output across platforms and compilers is a design goal. It has been verified only on
  Linux with GCC 13 so far.

## Alternatives considered

- **GPU rendering with readback**, in the GUI or in CI: needs a context and usually a display,
  and its pixels differ between drivers.
- **llvmpipe or SwiftShader**: large dependencies whose output changes between versions, and not
  uniformly available on every target platform.
- **Exact pixels replaced by a diff tolerance**: tolerance stays as a second line of defence (the
  perceptual diff and per-story `SnapshotOptions`), but with tolerance alone "identical" would
  not hold.
- **Barycentric interpolation**, the plan's first formulation: the two triangles of a rectangle
  could round a texture coordinate differently, which made an exact fast path impossible. Plane
  equations replaced it.
