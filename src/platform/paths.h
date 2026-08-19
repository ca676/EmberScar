// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Per-user writable paths.
// The game used to write settings.dat into the current working directory.
// That silently fails when the game is installed somewhere read-only
// (Program Files, /usr/games, a read-only AppImage mount) and it puts one
// user's settings in another user's way on a shared machine.

#pragma once

#include <string>

namespace Paths {

// Returns the directory settings should be written to, creating it if needed:
//   Windows  %APPDATA%\\EmberScar
//   macOS    ~/Library/Application Support/EmberScar
//   Linux    $XDG_CONFIG_HOME/EmberScar, else ~/.config/EmberScar
// Falls back to "." if none of the above is usable, which keeps the old
// behaviour rather than losing settings entirely.
const std::string &ConfigDir();

// ConfigDir() + "/" + name.
std::string ConfigFile(const char *name);

// Where releases before the per-user path change wrote their settings. Read
// once at start-up so existing players keep their key bindings.
std::string LegacyConfigFile(const char *name);

} // namespace Paths
