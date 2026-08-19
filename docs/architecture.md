# Architecture

## The short version

One process, one thread, one fixed-size canvas. Everything renders into a
1024×720 `RenderTexture2D` which is then letterboxed to whatever the window
actually is. Two top-level screens — lobby and raid — swap in `main.cpp`.

```
main.cpp
  Application            owns window / audio / font / render target / atlas
  while (!WindowShouldClose())
      dt = min(GetFrameTime(), 1/20)
      screen == Lobby ->  DrawLobby(...)        ui/lobby.cpp
      screen == Raid  ->  game.Update(dt)       game/game_engine_update.cpp
                          game.Draw(atlas)      game/game_engine_draw.cpp
```

## Module dependency order

Lower layers never include higher ones.

```
          core/          FlatMap, Random, physics, Constants   (no deps)
            |
      platform/          Screen, Paths                         (raylib)
            |
          i18n/          LOC table, font loading
            |
   audio/  input/        synthesis + mixer  |  rebindable actions
            |
          game/          map_def -> item_db -> world_types -> medical
                                                 |
                                          game_engine
            |
           ui/           lobby, atlas_debug
            |
         main.cpp
```

`src` is on the include path, so every include is written relative to the
source root (`#include "game/item_db.h"`) rather than with `../..` chains.

## Layers in detail

### `core/`

Header-only utilities with no raylib dependency beyond `Rectangle`/`Vector2`.

- **`flat_map.h`** — a sorted `std::vector` of key/value pairs with binary
  search. The tables it holds (items, sprite frames) are built once at start-up
  and then only read, so a contiguous array beats a node-based container.
- **`random.h`** — xorshift128. Seedable, which is what makes raid layouts
  reproducible from `MapDef::layoutSeed`. Not cryptographic, deliberately.
- **`physics.h`** — `ResolveLanding`, `ResolveHorizontal`, `SegmentHitsCircle`.
  Used by both the player and the AI.
- **`constants.h`** — pure balance data.

### `platform/`

- **`screen.h/.cpp`** — the letterbox. `UpdateLetterbox()` also fixes up
  raylib's mouse offset/scale so that mouse coordinates arrive in virtual
  canvas space and no UI code has to convert.

  Fullscreen uses `ToggleBorderlessWindowed()`, not `ToggleFullscreen()`. The
  comment in `ApplyFullscreen` explains why at length: exclusive fullscreen
  changes the display mode, which on Windows tends to cost the window its
  keyboard focus. Since the game renders to a fixed-size texture anyway, there
  is nothing to gain from a real mode switch.

- **`paths.h/.cpp`** — per-user configuration directory.

### `i18n/`

`LOC[LOC_COUNT][LANG_COUNT]` is a plain 2-D table of `const char *`; `T(key)`
indexes it with the current language. Adding a language means adding a column
to *every* row.

`LoadUiFont()` walks a candidate list of system fonts, bakes only the
codepoints the game actually uses (collected by concatenating the entire `LOC`
table plus `AppendExtraGlyphs`), and probes three characters — one Chinese, one
Japanese, one Korean — to decide which languages the font can render. A
language the font cannot draw is not offered in the menu.

`.ttc` collections are handled by `ExtractFontFromTtc`, which rebuilds a
single-font `.ttf` in memory because raylib's loader does not read collections.

### `audio/`

Every sound effect is synthesised at start-up: noise generators, one-pole
filters, attack/decay envelopes, normalise, tail fade. No audio files ship with
the game.

Playback is voice-limited. Each `SfxId` has a base priority and volume;
`AcquireVoice` finds a free alias and `MakeRoom` will steal a quieter,
lower-priority voice when everything is busy. A mixed-buffer processor applies
a low-pass and gain ramp for the "indoors" / "narrow" acoustic spaces, driven
by `ClassifyZone` on the current zone name.

### `input/`

Everything gameplay-facing goes through an `InputAction`, never a raw key code.
A binding code is either a raylib key code or `BIND_MOUSE_FLAG | button`.

Three arrays are indexed by `InputAction` and must stay the same length:
`BIND_DEFAULT`, `g_bind`, `ACTION_LOC`.

`ActionDown`/`ActionPressed` both return `false` while a rebind capture is in
progress, so the key being captured cannot also fire the action it is being
bound to.

Settings are written atomically (temp file + rename) into the per-user config
directory, with a one-time read of the old working-directory location so
existing players keep their bindings.

### `game/`

- **`map_def.h/.cpp`** — three maps, each with up to four zones. A zone has an
  x range, a name, a colour tint and a loot multiplier.
- **`item_db.h/.cpp`** — a `FlatMap<ItemDef>` keyed by string id. Unknown ids
  resolve to an empty definition rather than crashing.
- **`medical.h`** — seven limbs, each with hp, bleeding and fracture state.
  `LimbFromRelativeY` maps a hit's vertical offset to a limb. Death is decided
  by head and thorax only.
- **`world_types.h`** — dumb aggregates for platforms, cover, doors, bullets,
  grenades, smoke, enemies, loot, corpses and particles.
- **`game_engine.h`** — `Game2DEngine`, the whole raid plus the persistent
  stash that survives it. Implementations are split by concern:

  | File | Contents |
  |---|---|
  | `_setup.cpp` | `Init`, `BuildPlatforms`, all `Spawn*` |
  | `_update.cpp` | `Update`, effect bookkeeping, zone heat |
  | `_combat.cpp` | shooting, reloading, damage, reinforcements, interactions |
  | `_progress.cpp` | stash, missions, achievements, raid outcomes |
  | `_draw.cpp` | world, entities, HUD, overlays |

### `ui/`

`DrawLobby` dispatches to one tab renderer. Tabs communicate by mutating
reference arguments; `DrawDeployTab` returns an `optional<GameMode>` once the
player confirms.

## Conventions worth knowing

- **Immediate-mode UI.** There is no widget tree; buttons are a rectangle plus
  a hit test, evaluated every frame.
- **Draw code never mutates simulation state.** Keep it that way.
- **Resource ownership is centralised** in `Application` (`main.cpp`) so that
  teardown happens in the right order relative to `CloseWindow()`.
- **`dt` is clamped once**, in `main.cpp`. Simulation code should use the value
  it is handed and not call `GetFrameTime()` itself.
