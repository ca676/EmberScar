// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Platform-specific configuration directories.

#include "platform/paths.h"

#include <cstdlib>
#include <string>

#include "raylib.h"

namespace Paths {
namespace {

bool EnsureDir(const std::string &path) {
  if (path.empty())
    return false;
  if (DirectoryExists(path.c_str()))
    return true;
  return MakeDirectory(path.c_str()) == 0;
}

std::string Env(const char *name) {
  const char *v = std::getenv(name);
  return (v != nullptr && v[0] != '\0') ? std::string(v) : std::string();
}

std::string ComputeConfigDir() {
  std::string base;
#if defined(_WIN32)
  base = Env("APPDATA");
  if (base.empty())
    base = Env("USERPROFILE");
#elif defined(__APPLE__)
  const std::string home = Env("HOME");
  if (!home.empty())
    base = home + "/Library/Application Support";
#else
  base = Env("XDG_CONFIG_HOME");
  if (base.empty()) {
    const std::string home = Env("HOME");
    if (!home.empty())
      base = home + "/.config";
  }
#endif
  if (base.empty() || !DirectoryExists(base.c_str()))
    return ".";

  const std::string dir = base + "/EmberScar";
  if (!EnsureDir(dir)) {
    TraceLog(LOG_WARNING,
             "PATHS: could not create '%s', falling back to the working "
             "directory",
             dir.c_str());
    return ".";
  }
  return dir;
}

} // namespace

const std::string &ConfigDir() {
  // Computed once: the answer cannot change while the process is running, and
  // this avoids hitting the filesystem on every save.
  static const std::string dir = ComputeConfigDir();
  return dir;
}

std::string ConfigFile(const char *name) { return ConfigDir() + "/" + name; }

std::string LegacyConfigFile(const char *name) { return std::string(name); }

} // namespace Paths
