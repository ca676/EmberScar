# Releasing (maintainer notes)

This describes how the maintainer produces an official build. It only matters
to whoever owns the private assets — contributors building from the public
source do not need any of this (see `assets/README.md`).

## Why this exists

The public repository intentionally does not contain:

- `assets/spritesheet.h` — the sprite atlas
- `background_ambient_lossless.hpp` — the ambient music track

Both are original assets kept private by choice; only the code is published
under MIT. See `THIRD_PARTY_NOTICES.md` for the reasoning.

## Recommended setup

Keep the two files somewhere **outside** this git repository — a private
folder, a private git submodule, or a private companion repo. Do not commit
them here even on a branch; `.gitignore` only stops *accidental* commits, it
does not protect history if someone commits them once and later regrets it.

A simple layout that works well:

```
~/ember-scar-private-assets/
  spritesheet.h
  background_ambient_lossless.hpp
```

## Building a release

```sh
# From a clean clone of the public repo:
git clone <this-repo> ember-scar && cd ember-scar

# Drop in the private assets (copy, or symlink if you prefer):
cp ~/ember-scar-private-assets/spritesheet.h assets/
cp ~/ember-scar-private-assets/background_ambient_lossless.hpp .

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

The resulting binary in `build/` (or `build/Release/` on multi-config
generators like Visual Studio) has the real atlas and ambient track compiled
in. That binary is what gets distributed — e.g. via itch.io, Steam, or a
GitHub Release upload. Do not attach it to a GitHub Release from a workflow
that has access to the private asset files unless you're sure that workflow's
logs/cache can't leak them; building locally and uploading by hand is the
simplest way to avoid that entirely.

## Windows: a console-less executable

`CMakeLists.txt` already sets `WIN32_EXECUTABLE` for Release builds on MSVC,
so the shipped `.exe` does not pop a console window.

## Versioning

`CMakeLists.txt` sets `project(... VERSION 1.0.0 ...)`. Bump it before
tagging a release; nothing currently reads it at runtime, but it's worth
keeping true for anyone inspecting the binary or the build files.

## What NOT to publish alongside a release

Don't attach `assets/spritesheet.h` or `background_ambient_lossless.hpp`
themselves to a GitHub Release, even as "source for reference" — that
republishes the exact thing being kept private. Only the compiled binary
should leave your machine.
