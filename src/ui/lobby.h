// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// The out-of-raid screen: deploy, stash, market, stats and settings tabs.

#pragma once

#include <optional>

#include "raylib.h"

#include "game/game_engine.h"

enum class LobbyTab { Deploy, Stash, Market, Stats, Settings };

struct ModeCard {
  Rectangle rect;
  GameMode mode;
  LocKey title;
  LocKey line1;
  LocKey line2;
  LocKey line3;
  const char *keyHint;
  Color accent;
};

// Each tab renders itself and reports back through the arguments it mutates.
// DrawDeployTab returns a mode once the player confirms a deployment.
std::optional<GameMode> DrawDeployTab(Game2DEngine &game, int &selMap,
                                      int &stage, GameMode &pendingMode,
                                      float dt, bool &startTutorial);
void DrawStashTab(Game2DEngine &game, GameMode previewMode);
void DrawMarketTab(Game2DEngine &game);
void DrawStatsTab(Game2DEngine &game);
void DrawSettingsTab(Game2DEngine &game);

// Draws the whole lobby (tab bar + active tab). Returns a mode when the player
// has committed to a raid.
std::optional<GameMode> DrawLobby(Game2DEngine &game, LobbyTab &tab,
                                  int &selMap, int &stage,
                                  GameMode &pendingMode, float dt,
                                  bool &startTutorial);
