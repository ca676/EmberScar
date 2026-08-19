// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Static level definitions: zones, spawn budgets and per-map balance.
// Adding a map means appending one entry to GAME_MAPS in map_def.cpp.

#pragma once

#include "raylib.h"

enum class GameMode { TacticalOps, CovertOps };
enum class RaidEndReason { None, KilledInAction, TimedOut, Abandoned };

struct Mission {
  enum class Type { KillAny, CollectValue, ExtractNoDeathKills };
  Type type = Type::KillAny;
  int target = 0;
  int progress = 0;
  int rewardMoney = 0;
  int rewardXp = 0;
  bool complete = false;
};

struct ZoneDef {
  float startX, endX;
  const char *name;
  Color tint;
  float lootMultiplier;
};

struct MapDef {
  const char *id;
  const char *displayName;

  const char *subtitle;
  const char *bossName;
  unsigned int layoutSeed;
  int tier;
  int unlockXp;
  int enemyMin, enemyMax;
  float eliteChance;
  float enemyHealthMult;
  float bossHealthMult;
  int lootBoxMin, lootBoxMax;
  int groundItemMin, groundItemMax;
  float rareLootBonus;
  float raidSeconds;
  Color accent;

  int zoneCount;
  ZoneDef zones[4];

  const char *nameLoc[4];
  const char *bossLoc[4];
  const char *subLoc[4];
};

// Number of playable maps. Defined in map_def.cpp via std::size() so it can
// never drift from the table.
extern const MapDef GAME_MAPS[];
constexpr int GAME_MAP_COUNT = 3;

// Bounds-checked map lookup. Out-of-range indices clamp to a valid map instead
// of reading past the end of the table.
inline const MapDef &MapAt(int index) {
  if (index < 0)
    index = 0;
  if (index >= GAME_MAP_COUNT)
    index = GAME_MAP_COUNT - 1;
  return GAME_MAPS[index];
}
