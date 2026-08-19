// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Plain data structures for everything that lives in a raid: platforms,
// cover, doors, projectiles, enemies, loot and cosmetic effects.
// These are deliberately dumb aggregates -- behaviour lives in the engine.

#pragma once

#include <string>
#include <vector>

#include "raylib.h"

#include "core/constants.h"
#include "game/item_db.h"

struct Platform {
  Rectangle rect;
  std::string tileSprite = "sprite_60";

  float speedMultiplier = 1.0f;
};

struct CoverObject {
  Rectangle rect;
  std::string sprite;
  float hp = 60.0f;
  float maxHp = 60.0f;
  bool isExplosive = false;
  float explosionRadius = 120.0f;
  float explosionDamage = 70.0f;
  bool alive = true;
};

struct Door {
  Vector2 pos;
  float angle = 0.0f;
  float targetAngle = 0.0f;
  float width = 18.0f;
  float height = 90.0f;
  bool isOpen = false;

  Rectangle SolidRect() const {
    return {pos.x - width * 0.5f, pos.y - height, width, height};
  }
  bool BlocksNow() const { return angle < 60.0f; }
};

struct InteractiveObject {
  Vector2 pos;
  std::string type;
  std::string sprite;
  bool isActive = false;
  float cooldown = 0.0f;
};

struct Bullet {
  Vector2 pos;
  Vector2 dir;
  float speed = Constants::BULLET_SPEED;
  float damage = 25.0f;
  float lifetime = Constants::BULLET_LIFETIME;
  bool alive = true;
  bool isEnemy = false;

  int shooterFaction = -1;
  float armorPen = 0.0f;
};

enum class ThrowableType { Frag, Flash, Smoke };

struct SmokeCloud {
  Vector2 pos;
  float radius = 150.0f;
  float life = 4.0f;
};

struct Grenade {
  Vector2 pos;
  Vector2 vel;
  float fuse = 1.6f;
  ThrowableType type = ThrowableType::Frag;
  bool alive = true;
  bool fromEnemy = false;
  int throwerFaction = -1;

  bool warnPlayed = false;
};

enum class EnemyRank { NormalScav, EliteScav, Boss };

enum class EnemyState { Patrol, Alert, Engage };

enum class Faction { PMC, SCAV, BOSS };

inline const char *FactionName(Faction f) {
  switch (f) {
  case Faction::PMC:
    return "PMC";
  case Faction::SCAV:
    return "SCAV";
  default:
    return "BOSS";
  }
}
inline Color FactionColor(Faction f) {
  switch (f) {
  case Faction::PMC:
    return ORANGE;
  case Faction::SCAV:
    return SKYBLUE;
  default:
    return RED;
  }
}

struct Enemy {
  Vector2 pos;
  Vector2 vel = {0, 0};
  float radius = Constants::ENEMY_RADIUS;
  float health = 80.0f;
  float maxHealth = 80.0f;
  float damage = 14.0f;
  float speed = Constants::ENEMY_SPEED;
  float timer = 0.0f;
  float shootCooldown = 0.0f;
  float patrolLeftX = 0.0f;
  float patrolRightX = 0.0f;
  int patrolDir = 1;
  bool alive = true;
  bool isGrounded = false;

  bool isMoving = false;
  float animTimer = 0.0f;
  int walkFrame = 0;

  int facingDir = 1;

  EnemyState state = EnemyState::Patrol;
  float reactionTimer = 0.0f;
  float strafeDir = 1.0f;
  float strafeTimer = 0.0f;
  float hurtTimer = 0.0f;

  EnemyRank rank = EnemyRank::NormalScav;

  std::string spriteBody = "sprite_167";
  std::string weaponId = "ak47";
  std::vector<ItemStack> lootTable;

  Faction faction = Faction::SCAV;

  float detectionMeter = 0.0f;

  int targetEnemyIdx = -1;

  float fireDelayTimer = 0.0f;

  float facingLerp = 1.0f;

  bool isHealing = false;
  float healTimer = 0.0f;
  float healCooldown = 0.0f;

  float grenadeCooldown = 6.0f;

  float aggressiveness = 0.6f;

  float armorValue = 0.0f;

  bool angeredByPlayer = false;

  bool isFlanking = false;
  float flankTimer = 0.0f;
  float flankTargetX = 0.0f;
};

struct EnemySpriteSpec {
  const char *frame;
  const char *botFrame;
};

FORCEINLINE EnemySpriteSpec GetEnemySpriteSpec(const Enemy &e) {
  static const char *normalWalk[5] = {"sprite_167", "sprite_168", "sprite_169",
                                      "sprite_170", "sprite_171"};
  static const char *eliteWalk[4] = {"sprite_200", "sprite_201", "sprite_202",
                                     "sprite_203"};
  static const char *bossTopWalk[8] = {"sprite_0", "sprite_1", "sprite_2",
                                       "sprite_3", "sprite_4", "sprite_5",
                                       "sprite_6", "sprite_7"};
  static const char *bossBotWalk[8] = {"sprite_47", "sprite_48", "sprite_49",
                                       "sprite_50", "sprite_51", "sprite_52",
                                       "sprite_53", "sprite_54"};

  if (e.hurtTimer > 0.0f && e.rank != EnemyRank::Boss) {
    return {"sprite_194", nullptr};
  }

  if (!e.isMoving) {
    switch (e.rank) {
    case EnemyRank::EliteScav:
      return {"sprite_205", nullptr};
    case EnemyRank::Boss:

      return {(e.walkFrame % 2 == 0) ? "sprite_114" : "sprite_115", nullptr};
    default:

      return {(e.state == EnemyState::Engage) ? "sprite_173"
                                              : e.spriteBody.c_str(),
              nullptr};
    }
  }

  switch (e.rank) {
  case EnemyRank::EliteScav:
    return {eliteWalk[e.walkFrame % 4], nullptr};
  case EnemyRank::Boss:
    return {bossTopWalk[e.walkFrame % 8], bossBotWalk[e.walkFrame % 8]};
  default:
    return {normalWalk[e.walkFrame % 5], nullptr};
  }
}

struct LootBox {
  Vector2 pos;
  Rectangle rect;
  std::string spriteId = "sprite_151";
  std::vector<ItemStack> items;
  bool isOpened = false;
};

struct GroundItem {
  Vector2 pos;
  std::string itemId;
  std::string sprite;
  float bobPhase = 0.0f;
  bool alive = true;
};

struct GroundDecor {
  Vector2 pos;
  std::string sprite;
  float scale = 1.0f;
};

enum class ExtractType { Free, Paid, Beacon };

struct ExtractPoint {
  Vector2 pos;
  float radius = Constants::EXTRACT_RADIUS;
  float timer = 0.0f;
  bool extracting = false;
  std::string name = "EXTRACTION POINT (HOLD HERE)";
  ExtractType type = ExtractType::Free;
  int cost = 0;
  bool unlocked = true;
};

struct ParticleEffect {

  static constexpr int MAX_FRAMES = 4;
  Vector2 pos;
  const char *frames[MAX_FRAMES] = {nullptr, nullptr, nullptr, nullptr};
  int frameCount = 0;
  float currentFrameTime = 0.0f;
  float frameDuration = 0.05f;
  float lifetime = 0.5f;
  float scale = 1.0f;
  int currentFrameIdx = 0;
  bool alive = true;
};

struct Corpse {
  Vector2 pos;
  std::string sprite;
  bool flipX = false;
  float scale = 0.85f;
  std::vector<ItemStack> loot;
  bool looted = false;
};
