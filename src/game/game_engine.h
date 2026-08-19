// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// The raid simulation: world generation, player state, AI, combat and the
// in-raid HUD, plus the persistent stash/progression that survives a raid.
//
// Implementations are split across game_engine_{setup,update,combat,
// progress,draw}.cpp; the grouping is by concern, not by call order.

#pragma once

#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

#include "raylib.h"
#include "raymath.h"

#include "audio/audio.h"
#include "core/constants.h"
#include "core/physics.h"
#include "core/random.h"
#include "game/item_db.h"
#include "game/map_def.h"
#include "game/medical.h"
#include "game/sprite_atlas.h"
#include "game/world_types.h"
#include "i18n/localization.h"
#include "input/input.h"

class Game2DEngine {

public:
  GameMode mode = GameMode::TacticalOps;
  int activeMapIndex = 0;
  const MapDef &ActiveMap() const { return MapAt(activeMapIndex); }

  Vector2 playerPos = {150.0f, 600.0f};
  Vector2 playerVel = {0.0f, 0.0f};
  bool isGrounded = false;
  bool isDead = false;
  bool isVictory = false;
  RaidEndReason endReason = RaidEndReason::None;

  float playerAnimTimer = 0.0f;
  int playerWalkFrame = 0;
  bool playerIsMoving = false;

  PlayerMedical medical;
  PlayerLoadout loadout;
  float raidTimeLeft = 600.0f;
  float fireTimer = 0.0f;
  float unstuckCooldown = 0.0f;

  float castTimer = 0.0f;
  float castMaxTime = 0.0f;
  std::string castingAction = "";

  bool showInventory = false;
  int money = 50000;
  int xp = 0;
  int raidKills = 0;
  int raidLootValue = 0;

  std::vector<ItemStack> stash = {
      {"ak47", 1, 0},       {"armor_t3", 2, 0}, {"helmet_t3", 2, 0},
      {"ammo_545", 900, 0}, {"grenade", 20, 0}, {"bandage", 6, 0},
      {"medkit", 2, 0},     {"splint", 2, 0},   {"painkiller", 2, 0},
  };
  std::string equippedWeapon = "ak47";
  std::string equippedArmor = "armor_t3";
  std::string equippedHelmet = "helmet_t3";

  int reputationPMC = 0, reputationSCAV = 0;
  int RepOf(Faction f) const {
    return (f == Faction::PMC)    ? reputationPMC
           : (f == Faction::SCAV) ? reputationSCAV
                                  : 0;
  }

  int raidsCompleted = 0;
  int raidsDeployed = 0;

  int statExtractions = 0, statDeaths = 0, statTotalKills = 0, statBestLoot = 0;

  std::vector<bool> achievements = std::vector<bool>(4, false);
  std::string achievePopup = "";
  float achievePopupTimer = 0.0f;
  bool usedMedkitThisRaid = false;
  bool tutorialDone = false;
  std::string marketMsg = "";
  float marketMsgTimer = 0.0f;

  Faction playerFaction = Faction::PMC;
  bool playerBetrayed = false;
  float betrayalGrace = 0.0f;
  float friendlyFireMsg = 0.0f;

  Vector2 lastGunshotPos = {0, 0};
  float gunshotTimer = 0.0f;
  Vector2 lastAttackerPos = {0, 0};
  float damageDirTimer = 0.0f;

  float jumpBufferTimer = 0.0f;

  float currentRecoil = 0.0f;
  float spreadAccum = 0.0f;
  bool useApAmmo = false;
  std::string loadedAmmoType = "ammo_545";

  std::vector<Mission> missions;

  float airdropTimer = 0.0f;
  bool airdropDone = false;
  float patrolTimer = 0.0f;
  bool patrolDone = false;
  Vector2 pingPosition = {0, 0};
  float pingTimer = 0.0f;
  float hudAlpha = 1.0f;

  float playerFacingLerp = 1.0f;

  bool mapMirrored = false;
  bool wantLobby = false;
  bool isTutorial = false;
  bool bossPresent = false;
  float tutorialHintTimer = 0.0f;
  int tutorialStep = 0;
  void AddToStash(const ItemStack &it);
  int TakeFromStash(const std::string &id, int count);
  int StashCount(const std::string &id) const {
    for (const auto &s : stash)
      if (s.itemId == id)
        return s.count;
    return 0;
  }

  std::vector<Platform> platforms;
  std::vector<Enemy> enemies;
  std::vector<Bullet> bullets;
  std::vector<Grenade> grenades;
  std::vector<SmokeCloud> smokes;
  float flashScreenTimer = 0.0f;
  std::vector<LootBox> lootBoxes;
  std::vector<GroundItem> groundItems;
  std::vector<GroundDecor> groundDecor;
  std::vector<CoverObject> coverObjects;
  std::vector<Door> doors;
  std::vector<InteractiveObject> interactives;
  int ZoneAtX(float x) const;
  void AddHeat(float x, float amount);

  float zoneHeat[4] = {0, 0, 0, 0};
  float reinforceCooldown[4] = {0, 0, 0, 0};

  int reinforceWavesLeft = 3;
  float reinforceWarnTimer = 0.0f;
  int reinforceWarnZone = -1;
  Vector2 reinforceMarker = {0, 0};
  float reinforceMarkerTimer = 0.0f;

  int raidBestItemValue = 0;
  std::string raidBestItemName = "";
  float raidFarthestKill = 0.0f;
  float extractFadeTimer = 0.0f;

  bool intelPurchased = false;

  bool bossPlanned = false;
  bool plannedBossPresent = false;
  bool intelBossHint = false;
  int intelRichZone = -1;

  float exitChangeAt = -1.0f;
  bool exitChangeWarned = false, exitChangeDone = false;
  int exitChangeIdx = -1;

  int currentZone = 0;
  Color zoneTintCurrent = {20, 20, 20, 255};
  float zoneBannerTimer = 0.0f;
  const char *zoneBannerName = "";

  float blockadeTimer = 0.0f;
  bool blockadeWarned = false, blockadeFired = false;
  Vector2 blockadePos = {0, 0};
  std::vector<Corpse> corpses;
  std::vector<ParticleEffect> effects;
  ExtractPoint extractPoint;
  std::vector<ExtractPoint> extraExits;

  Camera2D camera;
  Vector2 cameraSmooth;
  void Init(GameMode playMode, int mapIndex, bool tutorial = false);
  void BuildPlatforms();

  struct StandSpot {
    Vector2 pos;
    float leftX;
    float rightX;
  };
  std::vector<StandSpot> GatherStandSpots() const;
  void PopulateEnemyLoadout(Enemy &e);
  void SpawnEnemies(const std::vector<StandSpot> &spots, size_t &cursor);

  enum class LootKind { Medical, Ammo, Valuables, Gear };
  void SpawnLootBoxes(const std::vector<StandSpot> &spots, size_t &cursor);
  void SpawnGroundItems();
  void SpawnLandmarks();
  void SpawnCoverAndProps();
  void SpawnGroundDecor();
  void CheckAchievements();
  void FinishExtraction();
  static float EnemyDamageAfterArmor(const Enemy &e, float raw, float pen,
                                     float blastFactor = 1.0f);
  float ArmoredDamage(float raw) const;
  void SpawnReinforcement(int zoneIdx);
  void RegisterKill(Enemy &e);
  void EndRaidCleanup();
  void AbandonRaid();
  void Update(float dt);
  void HandleShooting(float dt);
  void ReloadWeapon();
  void CollectItem(const ItemStack &it);
  bool ConsumeFromBackpack(const std::string &id);
  int BackpackCount(const std::string &id) const {
    for (const auto &b : loadout.backpack)
      if (b.itemId == id)
        return b.count;
    return 0;
  }
  void HandleInteractions();
  void StartCastMedical(const std::string &type);
  void CompleteCastAction();
  void UpdateEffects(float dt);
  void SpawnEffect(Vector2 pos, std::initializer_list<const char *> frames,
                   float lifetime, float scale = 0.5f);
  void Draw(const SpriteAtlas &atlas);
  void DrawDirectionIndicators();
  void DrawCompass();
  void DrawHUD(const SpriteAtlas &atlas);
};
