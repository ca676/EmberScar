// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Raid setup: level layout, enemy/loot placement and per-raid state reset.
// Everything here is driven by MapDef plus a per-raid random seed, so a
// given seed always produces the same layout.

#include "game/game_engine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

void Game2DEngine::Init(GameMode playMode, int mapIndex, bool tutorial) {
  mode = playMode;
  isTutorial = tutorial;

  playerFaction =
      (playMode == GameMode::CovertOps) ? Faction::SCAV : Faction::PMC;
  playerBetrayed = false;
  betrayalGrace = 0.0f;
  friendlyFireMsg = 0.0f;
  gunshotTimer = 0.0f;
  damageDirTimer = 0.0f;
  jumpBufferTimer = 0.0f;
  playerFacingLerp = 1.0f;

  mapMirrored = (RANDOM.Float() < 0.5f);
  wantLobby = false;
  tutorialStep = 0;
  tutorialHintTimer = 0.0f;

  if (!tutorial)
    ++raidsDeployed;
  activeMapIndex = std::clamp(mapIndex, 0, GAME_MAP_COUNT - 1);
  const MapDef &map = GAME_MAPS[activeMapIndex];
  playerPos = {150.0f, Constants::GROUND_Y - Constants::PLAYER_RADIUS};
  playerVel = {0.0f, 0.0f};
  medical.Reset();
  isDead = false;
  isVictory = false;
  endReason = RaidEndReason::None;
  raidTimeLeft = map.raidSeconds;
  fireTimer = 0.0f;
  castTimer = 0.0f;
  showInventory = false;
  raidKills = 0;
  raidLootValue = 0;
  unstuckCooldown = 0.0f;
  usedMedkitThisRaid = false;

  loadedAmmoType = "ammo_545";
  useApAmmo = false;

  for (int i = 0; i < 4; ++i) {
    zoneHeat[i] = 0.0f;
    reinforceCooldown[i] = 0.0f;
  }
  reinforceWarnTimer = 0.0f;
  reinforceWarnZone = -1;
  reinforceMarkerTimer = 0.0f;
  reinforceWavesLeft = 3;
  raidBestItemValue = 0;
  raidBestItemName = "";
  raidFarthestKill = 0.0f;
  extractFadeTimer = 0.0f;
  exitChangeWarned = false;
  exitChangeDone = false;

  bullets.clear();
  grenades.clear();
  smokes.clear();
  flashScreenTimer = 0.0f;
  effects.clear();
  corpses.clear();

  auto takeEquipped = [this](const std::string &id) -> ItemStack {
    if (id.empty() || TakeFromStash(id, 1) <= 0)
      return {"", 0, 0};
    const ItemDef &def = ItemDatabase::Get().GetDef(id);
    int ammo = (def.category == ItemCategory::Weapon) ? def.maxAmmo : 0;
    return {id, 1, ammo};
  };

  auto takeConsumable = [this](const std::string &id, int want) -> ItemStack {
    int got = TakeFromStash(id, want);
    return {id, got, 0};
  };

  if (isTutorial) {
    loadout.primaryWeapon = {"ak47", 1,
                             ItemDatabase::Get().GetDef("ak47").maxAmmo};
    loadout.armor = {"armor_t3", 1, 0};
    loadout.helmet = {"helmet_t3", 1, 0};
    loadout.backpack = {{"ammo_545", 240, 0},
                        {"grenade", 5, 0},
                        {"bandage", 3, 0},
                        {"medkit", 1, 0}};
  } else if (mode == GameMode::CovertOps) {
    ItemStack w = takeEquipped(equippedWeapon);
    loadout.primaryWeapon = w.itemId.empty() ? ItemStack{"pistol", 1, 15} : w;

    loadout.armor = {"", 0, 0};
    loadout.helmet = {"", 0, 0};
    loadout.backpack.clear();
    for (auto &s : {takeConsumable("ammo_545", 120),
                    takeConsumable("grenade", 2), takeConsumable("bandage", 2)})
      if (s.count > 0)
        loadout.backpack.push_back(s);
  } else {
    ItemStack w = takeEquipped(equippedWeapon);
    loadout.primaryWeapon = w.itemId.empty() ? ItemStack{"pistol", 1, 15} : w;
    loadout.armor = takeEquipped(equippedArmor);
    loadout.helmet = takeEquipped(equippedHelmet);
    loadout.backpack.clear();
    for (auto &s :
         {takeConsumable("ammo_545", 900), takeConsumable("grenade", 20),
          takeConsumable("flashbang", 4), takeConsumable("smoke", 4),
          takeConsumable("bandage", 4), takeConsumable("medkit", 1),
          takeConsumable("splint", 1), takeConsumable("painkiller", 1)})
      if (s.count > 0)
        loadout.backpack.push_back(s);
  }

  RANDOM.Seed(map.layoutSeed);
  BuildPlatforms();

  std::vector<StandSpot> worldSpots = GatherStandSpots();

  RANDOM.Reseed();
  size_t spotCursor = 0;
  SpawnEnemies(worldSpots, spotCursor);
  SpawnLootBoxes(worldSpots, spotCursor);
  SpawnGroundItems();
  SpawnGroundDecor();
  SpawnLandmarks();
  SpawnCoverAndProps();

  if (bossPresent) {
    for (const auto &en : enemies) {
      if (en.rank != EnemyRank::Boss)
        continue;
      for (int i = 0; i < 6; ++i) {
        GroundDecor gd;
        gd.pos = {
            RANDOM.Float(en.patrolLeftX - 220.0f, en.patrolRightX + 60.0f),
            Constants::GROUND_Y - RANDOM.Float(2.0f, 10.0f)};
        gd.sprite = "sprite_266";
        gd.scale = RANDOM.Float(0.8f, 1.3f);
        groundDecor.push_back(gd);
      }
      break;
    }
  }

  exitChangeIdx = -1;
  exitChangeAt = -1.0f;
  if (!isTutorial && RANDOM.Float() < 0.55f) {
    exitChangeIdx = 0;
    exitChangeAt = ActiveMap().raidSeconds * RANDOM.Float(0.4f, 0.65f);
  }

  missions.clear();
  airdropDone = patrolDone = false;
  airdropTimer = patrolTimer = 0.0f;
  blockadeTimer = 0.0f;
  blockadeWarned = blockadeFired = false;
  if (!isTutorial) {
    int n = RANDOM.Int(2, 3);
    for (int i = 0; i < n; ++i) {
      Mission ms;
      int roll = RANDOM.Int(0, 2);
      if (roll == 0) {
        ms.type = Mission::Type::KillAny;
        ms.target = RANDOM.Int(3, 6);
        ms.rewardMoney = ms.target * 1200;
        ms.rewardXp = ms.target * 40;
      } else if (roll == 1) {
        ms.type = Mission::Type::CollectValue;
        ms.target = RANDOM.Int(3, 7) * 1000;
        ms.rewardMoney = ms.target / 2;
        ms.rewardXp = 150;
      } else {
        ms.type = Mission::Type::ExtractNoDeathKills;
        ms.target = 1;
        ms.rewardMoney = 4000;
        ms.rewardXp = 200;
      }
      missions.push_back(ms);
    }
  }

  if (mapMirrored) {
    auto mirrorX = [](float x) { return Constants::MAP_WIDTH - x; };
    for (auto &plat : platforms)
      plat.rect.x = mirrorX(plat.rect.x + plat.rect.width);
    for (auto &e : enemies) {
      e.pos.x = mirrorX(e.pos.x);
      float l = mirrorX(e.patrolRightX), r = mirrorX(e.patrolLeftX);
      e.patrolLeftX = l;
      e.patrolRightX = r;
      e.facingDir = -e.facingDir;
      e.patrolDir = -e.patrolDir;
      e.facingLerp = (e.facingDir > 0) ? 1.0f : 0.0f;
    }
    for (auto &b : lootBoxes) {
      b.pos.x = mirrorX(b.pos.x);
      b.rect.x = mirrorX(b.rect.x + b.rect.width);
    }
    for (auto &g : groundItems)
      g.pos.x = mirrorX(g.pos.x);
    for (auto &d : groundDecor)
      d.pos.x = mirrorX(d.pos.x);

    for (auto &c : coverObjects)
      c.rect.x = mirrorX(c.rect.x + c.rect.width);
    for (auto &d : doors)
      d.pos.x = mirrorX(d.pos.x);
    for (auto &io : interactives)
      io.pos.x = mirrorX(io.pos.x);
    playerPos.x = mirrorX(playerPos.x);
  }

  extractPoint = {{mapMirrored ? 200.0f : Constants::MAP_WIDTH - 200.0f,
                   Constants::GROUND_Y - 40.0f},
                  Constants::EXTRACT_RADIUS,
                  0.0f,
                  false,
                  "EXTRACTION ZONE"};

  extraExits.clear();
  if (!isTutorial) {
    ExtractPoint paid;
    paid.pos = {mapMirrored ? Constants::MAP_WIDTH - 900.0f : 900.0f,
                Constants::GROUND_Y - 40.0f};
    paid.name = "PAID EXFIL";
    paid.type = ExtractType::Paid;
    paid.cost = 2500;
    extraExits.push_back(paid);

    ExtractPoint beacon;
    beacon.pos = {Constants::MAP_WIDTH * 0.5f, Constants::GROUND_Y - 40.0f};
    beacon.name = "BEACON EXFIL";
    beacon.type = ExtractType::Beacon;
    beacon.unlocked = false;
    extraExits.push_back(beacon);
  }

  camera.target = playerPos;
  camera.offset = {Constants::SCREEN_WIDTH / 2.0f,
                   Constants::SCREEN_HEIGHT / 2.0f};
  camera.zoom = 1.0f;
  camera.rotation = 0.0f;
  cameraSmooth = playerPos;
}

void Game2DEngine::BuildPlatforms() {
  platforms.clear();

  platforms.push_back(
      {{0.0f, Constants::GROUND_Y, Constants::MAP_WIDTH, 80.0f}, "sprite_58"});

  const float maxJumpUp = 120.0f;
  const float maxStepDown = 240.0f;
  const float maxGapUp = 220.0f;
  const float maxGapFlat = 300.0f;
  const float minGap = 110.0f;
  const float minPlatformY = Constants::GROUND_Y - 260.0f;
  const float maxPlatformY = Constants::GROUND_Y - 90.0f;

  static const char *tilePalette[] = {"sprite_27", "sprite_28", "sprite_29",
                                      "sprite_30", "sprite_31", "sprite_32"};
  constexpr int tilePaletteSize = 6;

  float cursorX = 300.0f;
  float prevY = Constants::GROUND_Y;
  int guard = 0;
  while (cursorX < Constants::MAP_WIDTH - 420.0f && guard < 30) {
    guard++;

    bool resetToGround = RANDOM.Float() < 0.2f;
    float baseY = resetToGround ? Constants::GROUND_Y : prevY;

    float minY = std::max(minPlatformY, baseY - maxJumpUp);
    float maxY = std::min(maxPlatformY, baseY + maxStepDown);
    if (minY > maxY)
      std::swap(minY, maxY);
    float platY = RANDOM.Float(minY, maxY);

    float gapBudget = (platY < baseY - 1.0f) ? maxGapUp : maxGapFlat;
    float gapX = RANDOM.Float(minGap, gapBudget);
    cursorX += gapX;

    float width = RANDOM.Float(150.0f, 340.0f);
    if (cursorX + width > Constants::MAP_WIDTH - 260.0f)
      break;

    std::string tile = tilePalette[RANDOM.Int(0, tilePaletteSize - 1)];
    Platform pf;
    pf.rect = {cursorX, platY, width, 32.0f};
    pf.tileSprite = tile;

    pf.speedMultiplier = (RANDOM.Float() < 0.3f) ? 0.75f : 1.0f;
    platforms.push_back(pf);

    prevY = platY;
    cursorX += width;
  }
}

std::vector<Game2DEngine::StandSpot> Game2DEngine::GatherStandSpots() const {
  std::vector<StandSpot> spots;
  for (size_t i = 1; i < platforms.size(); ++i) {
    const Rectangle &r = platforms[i].rect;
    if (r.width < 100.0f)
      continue;
    int count = (r.width > 230.0f) ? 2 : 1;

    float margin = std::min(30.0f, r.width * 0.15f);
    for (int k = 0; k < count; ++k) {
      float t = (count == 1) ? 0.5f : (0.28f + 0.44f * k);
      spots.push_back({{r.x + r.width * t, r.y - 22.0f},
                       r.x + margin,
                       r.x + r.width - margin});
    }
  }
  int groundSpots = 9;
  for (int i = 0; i < groundSpots; ++i) {
    float x = 420.0f +
              (Constants::MAP_WIDTH - 820.0f) * (i / (float)(groundSpots - 1));
    x += RANDOM.Float(-70.0f, 70.0f);
    spots.push_back({{x, Constants::GROUND_Y - 20.0f},
                     x - Constants::ENEMY_PATROL_HALF_RANGE,
                     x + Constants::ENEMY_PATROL_HALF_RANGE});
  }

  for (size_t i = spots.size(); i > 1; --i) {
    size_t j = (size_t)RANDOM.Int(0, (int)i - 1);
    std::swap(spots[i - 1], spots[j]);
  }
  return spots;
}

void Game2DEngine::PopulateEnemyLoadout(Enemy &e) {
  const MapDef &map = ActiveMap();
  float roll = RANDOM.Float();

  e.rank =
      (roll < map.eliteChance) ? EnemyRank::EliteScav : EnemyRank::NormalScav;

  e.faction = (e.rank == EnemyRank::EliteScav) ? Faction::PMC : Faction::SCAV;

  e.armorValue = (e.rank == EnemyRank::EliteScav) ? 10.0f : 0.0f;

  e.aggressiveness = RANDOM.Float(0.3f, 0.9f);

  e.detectionMeter = std::min(0.85f, RepOf(e.faction) * 0.02f);
  if (e.rank == EnemyRank::EliteScav) {
    e.health = 130.0f * map.enemyHealthMult;
    e.maxHealth = e.health;

    e.spriteBody = "sprite_205";

    e.weaponId = (map.tier >= 3 && RANDOM.Float() < 0.5f) ? "ak47" : "smg";

    e.lootTable.push_back({e.weaponId, 1});
    e.lootTable.push_back({"ammo_545", RANDOM.Int(2, 4) * 30});
    if (RANDOM.Float() < 0.4f + map.rareLootBonus)
      e.lootTable.push_back({"battery", 1});
    if (RANDOM.Float() < 0.15f + map.rareLootBonus)
      e.lootTable.push_back({"armor_t3", 1});
  } else {
    e.health = 75.0f * map.enemyHealthMult;
    e.maxHealth = e.health;

    e.spriteBody = "sprite_167";
    e.weaponId = (RANDOM.Float() < 0.5f) ? "pistol" : "shotgun";
    e.lootTable.push_back({e.weaponId, 1});
    e.lootTable.push_back({"ammo_545", RANDOM.Int(1, 2) * 30});
    if (RANDOM.Float() < 0.5f)
      e.lootTable.push_back({"bandage", 1});
  }

  e.damage *= (0.85f + 0.2f * map.tier);
}

void Game2DEngine::SpawnEnemies(
    const std::vector<Game2DEngine::StandSpot> &spots, size_t &cursor) {
  enemies.clear();

  Vector2 bossSpot = {Constants::MAP_WIDTH - 380.0f,
                      Constants::GROUND_Y - 20.0f};
  float bossLeftX = bossSpot.x - 160.0f, bossRightX = bossSpot.x + 160.0f;
  float bossPlatX = -1.0f, bossPlatW = 0.0f;
  {
    float bestX = -1.0f;
    for (size_t i = 1; i < platforms.size(); ++i) {
      const Rectangle &r = platforms[i].rect;
      if (r.x > bestX && r.x < Constants::MAP_WIDTH - 260.0f) {
        bestX = r.x;
        bossSpot = {r.x + r.width * 0.5f, r.y - 22.0f};
        float margin = std::min(40.0f, r.width * 0.15f);
        bossLeftX = r.x + margin;
        bossRightX = r.x + r.width - margin;
        bossPlatX = r.x;
        bossPlatW = r.width;
      }
    }
  }

  if (spots.empty()) {
    Enemy fallback;
    fallback.pos = {500.0f, Constants::GROUND_Y - 20.0f};
    fallback.patrolLeftX = 380.0f;
    fallback.patrolRightX = 620.0f;
    enemies.push_back(fallback);
  }

  int available = (int)spots.size() - (int)cursor;
  int enemyCount = std::min(
      available, RANDOM.Int(ActiveMap().enemyMin, ActiveMap().enemyMax));
  enemyCount = std::max(enemyCount, 0);

  for (int i = 0; i < enemyCount && cursor < spots.size(); ++i) {
    const StandSpot &spot = spots[cursor++];

    if (bossPlatW > 0.0f && spot.pos.x >= bossPlatX - 5.0f &&
        spot.pos.x <= bossPlatX + bossPlatW + 5.0f) {
      if (cursor < spots.size()) {
        const StandSpot &fallbackSpot = spots[cursor++];
        Enemy e;
        e.pos = fallbackSpot.pos;
        e.patrolLeftX = fallbackSpot.leftX;
        e.patrolRightX = fallbackSpot.rightX;
        e.facingDir = (RANDOM.Float() < 0.5f) ? 1 : -1;
        e.patrolDir = e.facingDir;
        PopulateEnemyLoadout(e);
        enemies.push_back(e);
      }
      continue;
    }
    Enemy e;
    e.pos = spot.pos;
    e.patrolLeftX = spot.leftX;
    e.patrolRightX = spot.rightX;
    e.facingDir = (RANDOM.Float() < 0.5f) ? 1 : -1;
    e.patrolDir = e.facingDir;
    PopulateEnemyLoadout(e);
    enemies.push_back(e);
  }

  bool spawnBoss;
  if (isTutorial)
    spawnBoss = true;
  else if (bossPlanned)
    spawnBoss = plannedBossPresent;
  else
    spawnBoss = (RANDOM.Float() < 0.45f);
  bossPresent = spawnBoss;
  if (!spawnBoss)
    return;

  Enemy boss;
  boss.pos = bossSpot;
  boss.patrolLeftX = bossLeftX;
  boss.patrolRightX = bossRightX;
  boss.rank = EnemyRank::Boss;
  boss.armorValue = 15.0f;
  boss.faction = Faction::BOSS;

  boss.health = 320.0f * ActiveMap().bossHealthMult;
  boss.maxHealth = boss.health;
  boss.damage = 25.0f * ActiveMap().enemyHealthMult;
  boss.spriteBody = "sprite_114";
  boss.weaponId = "ak47";
  boss.lootTable.push_back({boss.weaponId, 1});
  boss.lootTable.push_back({"ammo_545", 120});
  boss.lootTable.push_back({"armor_t4", 1});
  boss.lootTable.push_back({"medkit", 1});

  if (RANDOM.Float() < 0.5f)
    boss.lootTable.push_back({"gold", 1});
  enemies.push_back(boss);
}

void Game2DEngine::SpawnLootBoxes(
    const std::vector<Game2DEngine::StandSpot> &spots, size_t &cursor) {
  lootBoxes.clear();

  constexpr float BOX_HALF_WIDTH = 20.0f;
  constexpr float MIN_BOX_GAP = 90.0f;

  int available = (int)spots.size() - (int)cursor;
  int wantMin = ActiveMap().lootBoxMin;
  int wantMax = ActiveMap().lootBoxMax + 3;
  int boxCount = std::min(available, RANDOM.Int(wantMin, wantMax));
  boxCount = std::max(boxCount, 0);

  int placed = 0;
  while (placed < boxCount && cursor < spots.size()) {
    Vector2 p = spots[cursor++].pos;

    bool tooClose = false;
    for (const auto &existing : lootBoxes) {
      if (std::fabs(existing.pos.y - p.y) > 30.0f)
        continue;
      float dx = std::fabs(existing.pos.x - p.x);
      if (dx < (BOX_HALF_WIDTH * 2.0f + MIN_BOX_GAP)) {
        tooClose = true;
        break;
      }
    }
    if (tooClose)
      continue;

    LootBox b;
    b.pos = p;
    b.rect = {p.x - BOX_HALF_WIDTH, p.y - BOX_HALF_WIDTH, BOX_HALF_WIDTH * 2.0f,
              BOX_HALF_WIDTH * 2.0f};

    float kindRoll = RANDOM.Float();
    LootKind kind;
    if (kindRoll < 0.32f)
      kind = LootKind::Medical;
    else if (kindRoll < 0.62f)
      kind = LootKind::Ammo;
    else if (kindRoll < 0.85f)
      kind = LootKind::Gear;
    else
      kind = LootKind::Valuables;
    switch (kind) {
    case LootKind::Medical:
      b.spriteId = "sprite_11";
      if (RANDOM.Float() < 0.65f)
        b.items.push_back({"bandage", RANDOM.Int(1, 3)});
      if (RANDOM.Float() < 0.35f)
        b.items.push_back({"splint", 1});
      if (RANDOM.Float() < 0.3f)
        b.items.push_back({"painkiller", RANDOM.Int(1, 2)});
      if (RANDOM.Float() < 0.15f)
        b.items.push_back({"medkit", 1});
      if (b.items.empty())
        b.items.push_back({"bandage", 1});
      break;
    case LootKind::Ammo:
      b.spriteId = "sprite_12";
      if (RANDOM.Float() < 0.7f)
        b.items.push_back({"ammo_545", RANDOM.Int(1, 3) * 30});
      if (RANDOM.Float() < 0.18f)
        b.items.push_back({"smg", 1});
      if (RANDOM.Float() < 0.08f)
        b.items.push_back({"shotgun", 1});
      if (b.items.empty())
        b.items.push_back({"ammo_545", 30});
      break;
    case LootKind::Valuables:
      b.spriteId = "sprite_151";
      if (RANDOM.Float() < 0.22f)
        b.items.push_back({"gold", RANDOM.Int(1, 2)});
      if (RANDOM.Float() < 0.45f)
        b.items.push_back({"money_bag", 1});

      if (RANDOM.Float() < 0.4f)
        b.items.push_back({"battery", RANDOM.Int(1, 2)});
      if (b.items.empty())
        b.items.push_back({"money_bag", 1});
      break;
    case LootKind::Gear:

      b.spriteId = "sprite_153";
      if (RANDOM.Float() < 0.4f)
        b.items.push_back({"helmet_t3", 1});
      if (RANDOM.Float() < 0.32f)
        b.items.push_back({"armor_t3", 1});
      if (RANDOM.Float() < 0.12f)
        b.items.push_back({"armor_t4", 1});
      if (b.items.empty())
        b.items.push_back({"helmet_t3", 1});
      break;
    }
    lootBoxes.push_back(b);
    ++placed;
  }
}

void Game2DEngine::SpawnGroundItems() {
  groundItems.clear();

  static const std::pair<const char *, const char *> pool[] = {
      {"ammo_545", "sprite_12"}, {"ammo_545", "sprite_12"},
      {"bandage", "sprite_97"},  {"bandage", "sprite_97"},
      {"battery", "sprite_82"},  {"money_bag", "sprite_183"},
      {"gold", "sprite_182"}};
  constexpr int poolSize = 7;

  int itemCount =
      RANDOM.Int(ActiveMap().groundItemMin, ActiveMap().groundItemMax);
  for (int i = 0; i < itemCount; ++i) {
    float x = RANDOM.Float(200.0f, Constants::MAP_WIDTH - 200.0f);
    GroundItem gi;
    gi.pos = {x, Constants::GROUND_Y - 22.0f};
    auto &choice = pool[RANDOM.Int(0, poolSize - 1)];
    gi.itemId = choice.first;
    gi.sprite = choice.second;
    gi.bobPhase = RANDOM.Float(0.0f, 6.28f);
    groundItems.push_back(gi);
  }
}

void Game2DEngine::SpawnLandmarks() {
  static const char *marks[3] = {"sprite_75", "sprite_74", "sprite_29"};
  for (int i = 0; i < 3; ++i) {
    GroundDecor gd;
    gd.pos = {Constants::MAP_WIDTH * (0.25f + 0.25f * i),
              Constants::GROUND_Y - 58.0f};
    gd.sprite = marks[i];
    gd.scale = 2.4f;
    groundDecor.push_back(gd);
  }
}

void Game2DEngine::SpawnCoverAndProps() {
  coverObjects.clear();
  doors.clear();
  interactives.clear();

  int coverCount = RANDOM.Int(7, 12);
  for (int i = 0; i < coverCount; ++i) {
    float x = RANDOM.Float(350.0f, Constants::MAP_WIDTH - 350.0f);

    Rectangle probe = {x - 24.0f, Constants::GROUND_Y - 46.0f, 48.0f, 46.0f};
    bool clash = false;
    for (const auto &b : lootBoxes)
      if (CheckCollisionRecs(probe, b.rect)) {
        clash = true;
        break;
      }
    for (const auto &oc : coverObjects)
      if (CheckCollisionRecs(probe, oc.rect)) {
        clash = true;
        break;
      }
    if (clash)
      continue;

    CoverObject c;
    bool explosive = (RANDOM.Float() < 0.28f);
    c.isExplosive = explosive;
    if (explosive) {

      c.sprite = "sprite_96";
      c.hp = c.maxHp = 35.0f;
      c.rect = {x - 14.0f, Constants::GROUND_Y - 42.0f, 28.0f, 42.0f};
      c.explosionRadius = 130.0f;
      c.explosionDamage = 70.0f;
    } else {

      c.sprite = "sprite_27";
      c.hp = c.maxHp = 90.0f;
      c.rect = {x - 22.0f, Constants::GROUND_Y - 38.0f, 44.0f, 38.0f};
    }
    coverObjects.push_back(c);
  }

  for (int i = 1; i < ActiveMap().zoneCount; ++i) {
    float bx = ActiveMap().zones[i].startX;
    if (bx < 300.0f || bx > Constants::MAP_WIDTH - 300.0f)
      continue;
    Door d;
    d.pos = {bx, Constants::GROUND_Y};
    doors.push_back(d);
  }

  int alarmCount = RANDOM.Int(1, 2);
  for (int i = 0; i < alarmCount; ++i) {
    InteractiveObject io;
    io.pos = {RANDOM.Float(600.0f, Constants::MAP_WIDTH - 600.0f),
              Constants::GROUND_Y - 30.0f};
    io.type = "alarm";
    io.sprite = "sprite_82";
    interactives.push_back(io);
  }
}

void Game2DEngine::SpawnGroundDecor() {
  groundDecor.clear();
  static const char *decorPalette[] = {"sprite_25", "sprite_26", "sprite_70",
                                       "sprite_71", "sprite_94", "sprite_98"};
  constexpr int decorPaletteSize = 6;
  int decorCount = RANDOM.Int(16, 24);
  for (int i = 0; i < decorCount; ++i) {
    GroundDecor gd;
    gd.pos = {RANDOM.Float(80.0f, Constants::MAP_WIDTH - 80.0f),
              Constants::GROUND_Y - RANDOM.Float(2.0f, 16.0f)};
    gd.sprite = decorPalette[RANDOM.Int(0, decorPaletteSize - 1)];
    gd.scale = RANDOM.Float(0.7f, 1.15f);
    groundDecor.push_back(gd);
  }
}
