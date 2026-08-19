# Assets

Two files that ship in official builds are **not** part of this public source
tree. Both are original work created for this project; the maintainer has
chosen to keep them out of the public repository and distribute them only
compiled into released binaries. See
[`../THIRD_PARTY_NOTICES.md`](../THIRD_PARTY_NOTICES.md) for the reasoning and
[`../RELEASING.md`](../RELEASING.md) for how official builds are produced.

If you're building from this repository directly, expect a version of the
game with **no sprites and no ambient music track**. Everything else —
gameplay, AI, the lobby, sound *effects* (which are synthesised at runtime,
not asset files) — works normally.

## `spritesheet.h`

The sprite atlas, embedded as a C byte array. The build expects this exact
interface:

```c
static const unsigned char spritesheet_png[];
static const unsigned int  spritesheet_png_len;
```

`spritesheet_png` must decode as a PNG large enough to contain every rectangle
in the frame table in `src/game/sprite_atlas.cpp` — currently **2274 × 801**
pixels at minimum. `SpriteAtlas::Load()` warns at runtime for any frame that
falls outside the decoded image, which is the quickest way to spot a mismatch
if you ever regenerate the atlas.

### To build without the real artwork

```sh
python3 tools/make_placeholder_atlas.py assets/spritesheet.h
```

This writes a blank transparent image with the right dimensions, so the
project compiles and runs. No sprites render. CMake does this automatically
in CI (see `.github/workflows/ci.yml`) — you only need to run it by hand for
a local build.

### Regenerating the frame table

If the atlas image changes, the coordinates in `kSpriteFrames`
(`src/game/sprite_atlas.cpp`) need to be regenerated to match. The in-game
atlas inspector (`F3` by default) pages through the frames with their names
and rectangles drawn, which makes verification quick.

## `background_ambient_lossless.hpp`

Optional. If present anywhere on the include path, `src/audio/audio.cpp`
picks it up with `__has_include` and uses it as an embedded ambient music
track. The build works identically without it — the game just runs with no
ambient track. There is no placeholder needed for this one.
