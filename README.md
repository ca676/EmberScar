# Ember Scar

A 2D tactical extraction shooter built on [raylib](https://www.raylib.com/).
Deploy into a procedurally populated raid, fight or avoid the garrison, loot
what you can carry, and reach an extraction point before the timer runs out —
or lose everything you brought in.

> **This repository contains the game's code, not its art or ambient music.**
> Those are original assets kept private by choice — see
> [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) for why and
> [`assets/README.md`](assets/README.md) for what building from source gets
> you instead. If you're the maintainer producing an official build, see
> [`RELEASING.md`](RELEASING.md).

## Features

- **Localised limb damage** — seven hit zones, each with its own bleeding and
  fracture state. Only head and thorax are lethal; a leg fracture slows you
  down until you splint it.
- **Survival pressure** — hydration and energy drain over the raid, faster with
  a stomach wound.
- **Faction reputation** — play as PMC or SCAV; shooting your own side has
  consequences.
- **Reactive AI** — patrol / alert / engage states, per-zone "heat" that calls
  in reinforcement waves, and a boss on higher-tier maps.
- **Procedural audio** — every sound effect is synthesised at start-up. No
  audio files ship with the game.
- **Four languages** — English, 中文, 日本語, 한국어, using a CJK font found on
  the host system.
- **Fully rebindable controls**, keyboard and mouse.

## Building

Requires a C++17 compiler and CMake 3.16+. raylib is found on the system if
present and downloaded automatically otherwise.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/ember_scar
```

### Platform prerequisites

| Platform | Prerequisites |
|---|---|
| Windows | Visual Studio 2019+ or MinGW-w64 |
| macOS | Xcode command line tools |
| Linux | `libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev` |

### Assets

`assets/spritesheet.h` must be present at build time — it is the sprite atlas
embedded as a byte array. It is not included in this repository (see
[`assets/README.md`](assets/README.md)); building from source without it
requires a placeholder:

```sh
python3 tools/make_placeholder_atlas.py assets/spritesheet.h
```

This produces a build with no visible sprites. It's the right thing to do for
working on non-visual code; it is not how official releases are built.

`background_ambient_lossless.hpp` is the same situation but fully optional —
without it the game just runs with no ambient track, no placeholder needed.

## Controls

Everything is rebindable in **Settings**. Defaults:

| Action | Key |
|---|---|
| Move left / right | `A` / `D` (also `←` / `→`) |
| Jump | `Space` (also `W`) |
| Sprint | `Left Shift` |
| Fire | Mouse Left |
| Reload | `R` |
| Interact / loot | `F` (also `E`) |
| Inventory | `Tab` (also `I`) |
| Unstuck | `U` |
| Toggle AP ammo | `Z` |
| Ping location | Mouse Middle |
| Throw frag / flash / smoke | `G` / `H` / `J` |
| Bandage / medkit / splint | `1` / `2` / `3` |
| Painkiller / ration / water | `4` / `5` / `6` |
| Abandon raid | `M` (press twice to confirm) |
| Skip tutorial | `Esc` |
| Mute audio | `N` |
| Atlas debug view | `F3` |
| Fullscreen | `F11` (also `Alt`+`Enter`) |

Settings are stored per user:

- Windows — `%APPDATA%\EmberScar\settings.dat`
- macOS — `~/Library/Application Support/EmberScar/settings.dat`
- Linux — `$XDG_CONFIG_HOME/EmberScar/settings.dat` (or `~/.config/...`)

## Project layout

```
src/
  core/       FlatMap, RNG, physics helpers, gameplay constants
  platform/   window & letterbox handling, per-user config paths
  i18n/       four-language string table and CJK font loading
  audio/      procedural SFX synthesis, mixer and voice management
  input/      rebindable actions and settings persistence
  game/       map data, items, medical model, world types, raid engine
  ui/         lobby screens and the atlas debug overlay
  main.cpp    subsystem lifetime and the top-level screen loop
```

The raid simulation lives in `Game2DEngine` (`src/game/game_engine.h`), with
implementations split by concern across `game_engine_setup.cpp`,
`_update.cpp`, `_combat.cpp`, `_progress.cpp` and `_draw.cpp`.

Rendering always targets a fixed 1024×720 render texture that is letterboxed to
the window, so no gameplay or UI code deals with the real window size.

See [`docs/architecture.md`](docs/architecture.md) for a fuller tour and
[`docs/refactoring.md`](docs/refactoring.md) for known rough edges.

## Contributing

See [`CONTRIBUTING.md`](CONTRIBUTING.md). Run `clang-format` before sending a
patch; the repository ships a `.clang-format`.

## License

MIT — see [`LICENSE`](LICENSE). This covers the code, including the gameplay
logic and the balance/content tables in `src/game/item_db.cpp` and
`src/game/map_def.cpp` (weapon stats, map layouts, spawn rates — all plain,
readable data). Combined with an original art/audio set of their own, anyone
is free to build and distribute a full derivative game from this repository.
If that is not the intended effect, keep the balance data out of the public
tree the same way the art and audio are kept out (see `THIRD_PARTY_NOTICES.md`
and `RELEASING.md` for the pattern), or license the repository differently.
