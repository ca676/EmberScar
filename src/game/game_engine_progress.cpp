// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Stash management, missions, achievements and raid outcomes.

#include "game/game_engine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

void Game2DEngine::AddToStash(const ItemStack &it) {
  if (it.itemId.empty() || it.count <= 0)
    return;
  for (auto &s : stash) {
    if (s.itemId == it.itemId) {
      s.count += it.count;
      return;
    }
  }
  stash.push_back(it);
}

int Game2DEngine::TakeFromStash(const std::string &id, int count) {
  for (size_t i = 0; i < stash.size(); ++i) {
    if (stash[i].itemId == id) {
      int taken = std::min(count, stash[i].count);
      stash[i].count -= taken;
      if (stash[i].count <= 0)
        stash.erase(stash.begin() + i);
      return taken;
    }
  }
  return 0;
}

void Game2DEngine::CheckAchievements() {
  auto unlock = [&](int idx, const char *name) {
    if (idx < (int)achievements.size() && !achievements[idx]) {
      achievements[idx] = true;
      achievePopup = name;
      achievePopupTimer = 4.0f;
    }
  };
  if (statExtractions >= 1)
    unlock(0, "ACHIEVEMENT: First Extraction");
  if (statTotalKills >= 50)
    unlock(1, "ACHIEVEMENT: Veteran (50 kills)");
  if (statBestLoot >= 50000)
    unlock(2, "ACHIEVEMENT: Big Score ($50k raid)");
}

void Game2DEngine::FinishExtraction() {

  extractFadeTimer = 0.5f;
  isVictory = true;
  if (isTutorial) {

    tutorialDone = true;
    extractPoint.extracting = false;
    return;
  }
  money += raidLootValue + 10000;
  xp += raidKills * 100 + 300;

  EndRaidCleanup();
  ++statExtractions;

  ++raidsCompleted;
  statTotalKills += raidKills;
  statBestLoot = std::max(statBestLoot, raidLootValue);

  for (auto &ms : missions) {
    if (ms.complete)
      continue;
    bool done = false;
    switch (ms.type) {
    case Mission::Type::KillAny:
      done = (raidKills >= ms.target);
      break;
    case Mission::Type::CollectValue:
      done = (raidLootValue >= ms.target);
      break;
    case Mission::Type::ExtractNoDeathKills:
      done = !usedMedkitThisRaid;
      break;
    }
    if (done) {
      ms.complete = true;
      money += ms.rewardMoney;
      xp += ms.rewardXp;
    }
  }

  CheckAchievements();

  if (loadout.primaryWeapon.itemId != "")
    AddToStash({loadout.primaryWeapon.itemId, 1, 0});
  if (loadout.armor.itemId != "")
    AddToStash({loadout.armor.itemId, 1, 0});
  if (loadout.helmet.itemId != "")
    AddToStash({loadout.helmet.itemId, 1, 0});
  for (const auto &it : loadout.backpack)
    AddToStash(it);
}

void Game2DEngine::EndRaidCleanup() {
  intelPurchased = false;
  bossPlanned = false;
}

void Game2DEngine::AbandonRaid() {
  if (isTutorial) {
    tutorialDone = true;
    isTutorial = false;
    wantLobby = true;
    return;
  }
  isDead = true;
  ++statDeaths;
  EndRaidCleanup();
  endReason = RaidEndReason::Abandoned;
}
