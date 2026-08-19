# Third-Party Notices

The MIT license in `LICENSE` covers **the source code in `src/` only**. It
does not automatically cover artwork, fonts, or audio — those are listed here
separately, whether they come from a third party or from the project itself.

---

## 1. raylib — third-party, resolved ✅

- **Upstream:** https://github.com/raysan5/raylib
- **License:** zlib/libpng
- **How it is used:** linked as a library; fetched by CMake at configure time
  (or found on the system). No raylib source is vendored into this repository.
- **Compatibility:** zlib is permissive and MIT-compatible. Nothing to do
  beyond keeping this notice.

## 2. `assets/spritesheet.h` — original work, kept private by design 🔒

The sprite atlas is an **original asset created for this project**. The
maintainer has chosen not to publish it: this repository ships the game's
*code* under MIT, not its *art*. Official builds embed the real atlas at
compile time; the public source tree does not include it.

This is a deliberate, ordinary split — comparable to an open-source game
engine whose shipped game uses proprietary content — not a licensing question
that needs resolving. See [`RELEASING.md`](RELEASING.md) for how official
builds are produced, and [`assets/README.md`](assets/README.md) for what a
contributor building from source gets instead (a blank placeholder; see below).

## 3. UI fonts — third-party, resolved ✅

`src/i18n/localization.cpp` loads a CJK-capable font **from the user's own
system at runtime**:

- Windows — `msjh.ttc`, `msyh.ttc`, `meiryo.ttc`, `simsun.ttc`, `kaiu.ttf`, `malgun.ttf`
- macOS — `PingFang.ttc`, `Hiragino Sans GB.ttc`
- Linux — Noto Sans CJK, WenQuanYi Micro Hei

No font files are redistributed, so there is no licensing question. This is
the right design and should stay that way regardless of how the art/audio
question is resolved.

The game also looks for `ui_font.ttf` / `ui_font.ttc` / `ui_font.otf` in the
working directory, letting a user supply their own font. Also fine.

## 4. `background_ambient_lossless.hpp` — original work, kept private by design 🔒

Same situation as the sprite atlas: an original ambient track, embedded and
compiled into official builds, deliberately excluded from the public source.
`src/audio/audio.cpp` includes it conditionally with `__has_include`, so the
project builds and runs fine without it — building from the public repo just
produces a version with no ambient music track.

All **sound effects** (as opposed to the ambient track) are synthesised
procedurally at runtime in `src/audio/audio.cpp`, so they carry no
third-party or asset-distribution concerns at all.

---

## What building from the public source gets you

Because items 2 and 4 above are intentionally not published, a plain
`git clone` + `cmake --build` gives a fully compiling, fully playable-in-the-
mechanical-sense build with **no sprites and no ambient track** — see
`tools/make_placeholder_atlas.py`. That is expected, not a bug report waiting
to happen. `README.md` and `assets/README.md` say this explicitly so
contributors are not surprised.
