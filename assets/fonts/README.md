# Embedded fonts

These files are compiled into `dsb_assets` (see `src/assets/CMakeLists.txt`). They are part of
the snapshot contract: every machine renders stories with exactly these bytes, so changing a
file changes every baseline. `tests/unit/assets/fonts_test.cpp` pins the size and FNV-1a hash of
each file; update it, and regenerate the baselines, in the same commit as the font.

| File | Font | Version | Licence | Source |
|------|------|---------|---------|--------|
| `Inter-Regular.ttf` | Inter Regular | 4.1 | SIL OFL 1.1 (`LICENSE-Inter.txt`) | `Inter-4.1.zip`, `extras/ttf/` |
| `Inter-SemiBold.ttf` | Inter SemiBold | 4.1 | SIL OFL 1.1 (`LICENSE-Inter.txt`) | `Inter-4.1.zip`, `extras/ttf/` |
| `JetBrainsMono-Regular.ttf` | JetBrains Mono Regular | 2.304 | SIL OFL 1.1 (`LICENSE-JetBrainsMono.txt`) | `JetBrainsMono-2.304.zip`, `fonts/ttf/` |
| `lucide.ttf` | Lucide icons | 1.88.0 | ISC, some icons MIT (`LICENSE-Lucide.txt`) | `lucide-font-1.88.0.zip`, `lucide-font/` |

The fonts are unmodified. Release archives:

| Archive | URL | SHA-256 |
|---------|-----|---------|
| `Inter-4.1.zip` | https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip | `9883fdd4a49d4fb66bd8177ba6625ef9a64aa45899767dde3d36aa425756b11e` |
| `JetBrainsMono-2.304.zip` | https://github.com/JetBrains/JetBrainsMono/releases/download/v2.304/JetBrainsMono-2.304.zip | `6f6376c6ed2960ea8a963cd7387ec9d76e3f629125bc33d1fdcd7eb7012f7bbf` |
| `lucide-font-1.88.0.zip` | https://github.com/lucide-icons/lucide/releases/download/1.88.0/lucide-font-1.88.0.zip | `3d6897f9d557af354602445dfd414c7d955d7eb4d4b7cb3859f5408c2f5c24f0` |

`LICENSE-Lucide.txt` is the `LICENSE` file of the lucide repository at tag `1.88.0`; the other
licence files come from the archives.

| File | SHA-256 |
|------|---------|
| `Inter-Regular.ttf` | `40d692fce188e4471e2b3cba937be967878f631ad3ebbbdcd587687c7ebe0c82` |
| `Inter-SemiBold.ttf` | `78a843fade9d4612a5567302fb595b56976eb5fcebf4fea5a5912d638bafcde3` |
| `JetBrainsMono-Regular.ttf` | `a0bf60ef0f83c5ed4d7a75d45838548b1f6873372dfac88f71804491898d138f` |
| `lucide.ttf` | `a4b25cfe1e31c4b314d3d0fc8046bc3a12a9d056325a17b693eb126937d71c26` |

## Updating the icon font

1. Download `lucide-font-<version>.zip` from the Lucide releases and unpack it.
2. Copy `lucide-font/lucide.ttf` here and refresh `LICENSE-Lucide.txt`.
3. Regenerate the constants and the name table:
   `tools/generate_lucide_icons.py --info lucide-font/info.json --version <version>`.
4. Update the tables above and the pinned size and hash in `fonts_test.cpp`.

Code points can move between Lucide releases, so the font and the generated files must always
change together.

## Redistribution

The SIL Open Font License allows bundling the fonts with software, provided that the copyright
notice and the licence travel with them. Binary distributions of DearStorybook therefore ship
`THIRD_PARTY_NOTICES.md` and the licence files of this directory.
