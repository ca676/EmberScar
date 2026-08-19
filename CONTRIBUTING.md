# Contributing

Thanks for taking an interest. This is a small project, so the process is
light.

## Before you start

Open an issue first for anything larger than a bug fix. Gameplay changes in
particular are easier to discuss before the code exists.

## Building

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DEMBER_SCAR_WERROR=ON
cmake --build build -j
```

`EMBER_SCAR_WERROR=ON` turns warnings into errors. CI uses it, so turning it on
locally saves a round trip.

## Code style

- Format with `clang-format` before committing. The repository has a
  `.clang-format`; run `clang-format -i` on the files you touched.
- C++17. No exceptions and no RTTI are relied on, but neither is banned.
- Two-space indent, 80 columns, `PascalCase` functions, `camelCase` variables,
  `g_` prefix for globals, `SCREAMING_CASE` for constants.
- Every file starts with an SPDX line:
  ```cpp
  // SPDX-License-Identifier: MIT
  ```

## Comments

Comments should explain **why**, not **what**. The code base already does this
well — several comments record the reasoning behind a non-obvious fix (for
example why `Screen::ApplyFullscreen` uses borderless windowed mode rather than
raylib's `ToggleFullscreen`). Please keep that habit; those notes are the main
defence against someone "simplifying" a fix back into a bug.

Comments in Traditional Chinese are welcome and are not going to be translated
away. If you are adding a comment that a future maintainer really must not
miss, consider writing it in both languages.

## Adding content

| What | Where |
|---|---|
| A new map | Append to `GAME_MAPS` in `src/game/map_def.cpp`, bump `GAME_MAP_COUNT` in `map_def.h` (a `static_assert` will tell you if you forget) |
| A new item | Add to the constructor in `src/game/item_db.cpp` |
| A new sound | Add an `SfxId`, a `Synth*` function, and register it in `Manager::BuildAllSfx` |
| A new language | Extend `Language`/`LANG_COUNT`, add a column to every row of `LOC`, add a probe codepoint in `LoadUiFont` |
| A new bindable action | Add to `InputAction`, `BIND_DEFAULT` and `ACTION_LOC` — all three arrays are indexed by action and must stay the same length |

## Things to be careful about

- **Never unload a raylib resource after `CloseWindow()`.** Textures, fonts and
  sounds are GPU/driver handles; releasing one without a context crashes. The
  `Application` class in `main.cpp` exists to enforce the order — put new
  resources in it rather than in a local variable.
- **Don't use raw `GetFrameTime()` in simulation code.** `main.cpp` clamps it;
  an unclamped spike lets objects tunnel through collision.
- **Parallel arrays indexed by enum** (`BIND_DEFAULT`, `ACTION_LOC`, `LOC`)
  have no compile-time length check against their enum. Adding an entry to one
  and not the others reads out of bounds.

## Licensing of contributions

By submitting a patch you agree it is licensed under the MIT license in
`LICENSE`. Do not contribute art, fonts or audio you do not have the right to
redistribute.

The project's own sprite atlas and ambient track are intentionally not in this
repository — see `THIRD_PARTY_NOTICES.md`. Don't add them in a PR even if you
have access to them elsewhere; only the maintainer's release process should
touch those files (see `RELEASING.md`).
