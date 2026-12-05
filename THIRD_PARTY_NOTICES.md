# Third-party notices

DearStorybook includes or links the following third-party software. Each component keeps its own
licence; the full texts are in the files named below or in the component's source archive, which
the build downloads at the pinned version and checksum listed in `cmake/deps/`.

## Compiled into DearStorybook

| Component | Version | Licence | Used for |
|-----------|---------|---------|----------|
| [Dear ImGui](https://github.com/ocornut/imgui) | 1.93.1 (docking) | MIT | The immediate-mode UI that stories and the workbench draw with; includes its default fonts (see `docs/FONTS.md` in its archive) and, with `DSB_BUILD_GUI`, its SDL3 and OpenGL 3 backends |
| [nlohmann/json](https://github.com/nlohmann/json) | 3.12.0 | MIT | JSON for args, schemas, reports and the MCP protocol |
| [magic_enum](https://github.com/Neargye/magic_enum) | 0.10.0 | MIT | Enum names in reflected props |
| [md4c](https://github.com/mity/md4c) | 0.5.2 | MIT | Parsing the Markdown docs of components and stories in the workbench's Docs panel |
| [stb](https://github.com/nothings/stb) | commit `6b5799b` | MIT or public domain (Unlicense) | PNG encoding and decoding |
| [SDL](https://github.com/libsdl-org/SDL) | 3.4.22 | zlib | Window, OpenGL context and input of the graphical workbench (only with `DSB_BUILD_GUI`) |

## Fonts (in `assets/fonts/`)

| Font | Version | Licence | Licence file |
|------|---------|---------|--------------|
| [Inter](https://github.com/rsms/inter) | 4.1 | SIL Open Font License 1.1 | `assets/fonts/LICENSE-Inter.txt` |
| [JetBrains Mono](https://github.com/JetBrains/JetBrainsMono) | 2.304 | SIL Open Font License 1.1 | `assets/fonts/LICENSE-JetBrainsMono.txt` |
| [Lucide](https://github.com/lucide-icons/lucide) | 1.88.0 | ISC; icons derived from Feather: MIT | `assets/fonts/LICENSE-Lucide.txt` |

Origins and checksums of the font files are recorded in `assets/fonts/README.md`.

## Build and test only (not distributed)

| Component | Version | Licence |
|-----------|---------|---------|
| [GoogleTest](https://github.com/google/googletest) | 1.18.0 | BSD 3-Clause |
