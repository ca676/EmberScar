// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// The per-frame simulation step and cosmetic effect bookkeeping.
//
// NOTE: Update() is still one very large function. It is ordered as
// input -> player movement -> collision -> AI -> projectiles -> world
// events; see docs/refactoring.md for the planned decomposition.

#include "game/game_engine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

int Game2DEngine::ZoneAtX(float x) const {
  const MapDef &m = ActiveMap();
  for (int i = 0; i < m.zoneCount; ++i)
    if (x >= m.zones[i].startX && x < m.zones[i].endX)
      return i;
  return 0;
}

void Game2DEngine::AddHeat(float x, float amount) {
  int z = ZoneAtX(x);
  if (z >= 0 && z < 4)
    zoneHeat[z] = std::min(6.0f, zoneHeat[z] + amount);
}

void Game2DEngine::Update(float dt) {

  if (isDead || isVictory)
    return;

  if (isTutorial) {

    if (ActionPressed(ACT_SKIP_TUTORIAL)) {
      tutorialDone = true;
      isTutorial = false;
      wantLobby = true;
      return;
    }
    tutorialHintTimer += dt;

    if (tutorialStep <= 1 && tutorialHintTimer > 6.0f) {
      ++tutorialStep;
      tutorialHintTimer = 0.0f;
    }
  }

  if (ActionPressed(ACT_INVENTORY)) {
    showInventory = !showInventory;
    Audio::PlayUi();
  }

  raidTimeLeft -= dt;
  if (raidTimeLeft <= 0.0f) {
    isDead = true;
    EndRaidCleanup();
    endReason = RaidEndReason::TimedOut;
    return;
  }

  if (castTimer > 0.0f) {
    castTimer -= dt;
    if (castTimer <= 0.0f)
      CompleteCastAction();
  }
  if (fireTimer > 0.0f)
    fireTimer -= dt;
  if (castTimer <= 0.0f) {
    HandleShooting(dt);
    HandleInteractions();
  }

  medical.Update(dt);
  if (medical.limbs[static_cast<size_t>(BodyLimb::Head)].hp <= 0.0f ||
      medical.limbs[static_cast<size_t>(BodyLimb::Thorax)].hp <= 0.0f) {
    isDead = true;
    ++statDeaths;
    EndRaidCleanup();
    endReason = RaidEndReason::KilledInAction;

    if (isTutorial)
      tutorialDone = true;
    return;
  }

  float speedMult = 1.0f;
  if (medical.HasLegFracture() && medical.painkillerTimer <= 0.0f)
    speedMult = Constants::LEG_FRACTURE_SPEED_MULT;

  if (medical.HasLowStats())
    speedMult *= Constants::LOW_STAT_SPEED_MULT;

  float moveX = 0.0f;
  if (ActionDown(ACT_MOVE_LEFT))
    moveX -= 1.0f;
  if (ActionDown(ACT_MOVE_RIGHT))
    moveX += 1.0f;

  bool canSprint = (medical.energy > 0.0f);
  bool isRunning =
      canSprint && ActionDown(ACT_SPRINT) &&
      (medical.painkillerTimer > 0.0f || !medical.HasLegFracture());

  float terrainMult = 1.0f;
  for (const auto &plat : platforms) {
    if (playerPos.x + Constants::PLAYER_RADIUS > plat.rect.x &&
        playerPos.x - Constants::PLAYER_RADIUS <
            plat.rect.x + plat.rect.width &&
        std::fabs((playerPos.y + Constants::PLAYER_RADIUS) - plat.rect.y) <
            6.0f) {
      terrainMult = plat.speedMultiplier;
      break;
    }
  }
  float targetSpeed =
      (isRunning ? Constants::RUN_SPEED : Constants::WALK_SPEED) * speedMult *
      terrainMult;

  playerVel.x = moveX * targetSpeed;
  playerIsMoving = (moveX != 0.0f);
  if (playerIsMoving && isGrounded) {
    playerAnimTimer += dt;
    const float frameTime = isRunning ? 0.08f : 0.12f;
    if (playerAnimTimer >= frameTime) {
      playerAnimTimer = 0.0f;
      playerWalkFrame = (playerWalkFrame + 1) % 4;

      if (playerWalkFrame % 2 == 0) {

        bool soft = (terrainMult < 1.0f);
        Audio::g_audio.Play(soft ? Audio::SFX_FOOTSTEP_SOFT
                                 : Audio::SFX_FOOTSTEP);
      }
    }
  } else {
    playerAnimTimer = 0.0f;
    playerWalkFrame = 0;
  }

  playerPos.x += playerVel.x * dt;
  for (const auto &plat : platforms)
    ResolveHorizontal(playerPos.x, playerPos.y, Constants::PLAYER_RADIUS,
                      playerVel.x, plat.rect);
  for (const auto &box : lootBoxes)
    ResolveHorizontal(playerPos.x, playerPos.y, Constants::PLAYER_RADIUS,
                      playerVel.x, box.rect);

  for (const auto &c : coverObjects)
    if (c.alive)
      ResolveHorizontal(playerPos.x, playerPos.y, Constants::PLAYER_RADIUS,
                        playerVel.x, c.rect);
  for (const auto &d : doors)
    if (d.BlocksNow())
      ResolveHorizontal(playerPos.x, playerPos.y, Constants::PLAYER_RADIUS,
                        playerVel.x, d.SolidRect());

  playerVel.y += Constants::GRAVITY * dt;
  if (playerVel.y > Constants::MAX_FALL_SPEED)
    playerVel.y = Constants::MAX_FALL_SPEED;
  playerPos.y += playerVel.y * dt;

  isGrounded = false;
  for (const auto &plat : platforms) {
    if (ResolveLanding(playerPos.x, playerPos.y, Constants::PLAYER_RADIUS,
                       playerVel.y, dt, plat.rect)) {
      playerVel.y = 0.0f;
      isGrounded = true;
    }
  }
  for (const auto &box : lootBoxes) {
    if (ResolveLanding(playerPos.x, playerPos.y, Constants::PLAYER_RADIUS,
                       playerVel.y, dt, box.rect)) {
      playerVel.y = 0.0f;
      isGrounded = true;
    }
  }
  for (const auto &c : coverObjects) {
    if (c.alive &&
        ResolveLanding(playerPos.x, playerPos.y, Constants::PLAYER_RADIUS,
                       playerVel.y, dt, c.rect)) {
      playerVel.y = 0.0f;
      isGrounded = true;
    }
  }

  if (ActionPressed(ACT_JUMP))
    jumpBufferTimer = 0.12f;
  if (jumpBufferTimer > 0.0f)
    jumpBufferTimer -= dt;
  if (jumpBufferTimer > 0.0f && isGrounded && !medical.HasLegFracture()) {
    playerVel.y = Constants::JUMP_FORCE;
    isGrounded = false;
    jumpBufferTimer = 0.0f;
  }

  playerPos.x = std::clamp(playerPos.x, Constants::PLAYER_RADIUS,
                           Constants::MAP_WIDTH - Constants::PLAYER_RADIUS);

  if (unstuckCooldown > 0.0f)
    unstuckCooldown -= dt;

  if (!ActionDown(ACT_FIRE)) {
    float decay = powf(0.92f, 60.0f * dt);
    spreadAccum *= decay;
    currentRecoil *= decay;
  }

  if (ActionPressed(ACT_AMMO_TOGGLE)) {
    Audio::PlayUi();
    useApAmmo = !useApAmmo;
    std::string want = useApAmmo ? "ammo_545_ap" : "ammo_545";
    if (BackpackCount(want) <= 0) {
      zoneBannerName = useApAmmo ? "NO AP AMMO IN PACK" : "NO FMJ AMMO IN PACK";
      zoneBannerTimer = 1.8f;
    } else if (want != loadedAmmoType) {
      zoneBannerName = "PRESS R TO CHAMBER NEW AMMO TYPE";
      zoneBannerTimer = 1.8f;
    }
  }

  if (ActionPressed(ACT_PING)) {
    Audio::PlayUi();
    pingPosition = GetScreenToWorld2D(GetMousePosition(), camera);
    pingTimer = 10.0f;
  }
  if (pingTimer > 0.0f)
    pingTimer -= dt;

  bool inCombat =
      ActionDown(ACT_FIRE) || medical.painTimer > 8.5f || damageDirTimer > 0.0f;
  float wantAlpha = inCombat ? 1.0f : 0.35f;
  hudAlpha += (wantAlpha - hudAlpha) * std::min(1.0f, dt * 2.5f);

  if (medical.tookDamageThisFrame && castTimer > 0.0f) {
    castTimer = 0.0f;
    castingAction = "";
    zoneBannerName = "ACTION INTERRUPTED";
    zoneBannerTimer = 1.5f;
  }
  medical.tookDamageThisFrame = false;

  if (betrayalGrace > 0.0f)
    betrayalGrace -= dt;
  if (friendlyFireMsg > 0.0f)
    friendlyFireMsg -= dt;
  if (gunshotTimer > 0.0f)
    gunshotTimer -= dt;
  if (damageDirTimer > 0.0f)
    damageDirTimer -= dt;
  if (zoneBannerTimer > 0.0f)
    zoneBannerTimer -= dt;

  {
    const MapDef &m = ActiveMap();
    int z = 0;
    for (int i = 0; i < m.zoneCount; ++i) {
      if (playerPos.x >= m.zones[i].startX && playerPos.x < m.zones[i].endX) {
        z = i;
        break;
      }
    }
    if (z != currentZone) {
      currentZone = z;
      zoneBannerName = m.zones[z].name;
      zoneBannerTimer = 2.5f;

      Audio::g_audio.ApplySpace(Audio::ClassifyZone(m.zones[z].name));
    }

    Color want = m.zones[currentZone].tint;
    float k = std::min(1.0f, dt / 0.8f);
    zoneTintCurrent.r =
        (unsigned char)(zoneTintCurrent.r + (want.r - zoneTintCurrent.r) * k);
    zoneTintCurrent.g =
        (unsigned char)(zoneTintCurrent.g + (want.g - zoneTintCurrent.g) * k);
    zoneTintCurrent.b =
        (unsigned char)(zoneTintCurrent.b + (want.b - zoneTintCurrent.b) * k);
  }

  blockadeTimer += dt;
  if (!blockadeFired) {
    float trigger = ActiveMap().raidSeconds * 0.45f;
    if (!blockadeWarned && blockadeTimer > trigger - 5.0f) {
      blockadeWarned = true;
      blockadePos = {RANDOM.Float(700.0f, Constants::MAP_WIDTH - 700.0f),
                     Constants::GROUND_Y - 40.0f};
      zoneBannerName = "ROUTE BLOCKADE INCOMING";
      zoneBannerTimer = 5.0f;
    }
    if (blockadeWarned && blockadeTimer > trigger) {
      blockadeFired = true;
      CoverObject c;
      c.rect = {blockadePos.x - 26.0f, Constants::GROUND_Y - 76.0f, 52.0f,
                76.0f};
      c.sprite = "sprite_29";
      c.hp = c.maxHp = 200.0f;
      coverObjects.push_back(c);
      SpawnEffect(blockadePos, {"sprite_177", "sprite_178"}, 0.6f, 1.2f);
    }
  }

  if (!isTutorial && !airdropDone) {
    airdropTimer += dt;
    if (airdropTimer > ActiveMap().raidSeconds * 0.35f) {
      airdropDone = true;
      if (RANDOM.Float() < 0.6f) {
        float ax = RANDOM.Float(700.0f, Constants::MAP_WIDTH - 700.0f);
        LootBox drop;
        drop.pos = {ax, Constants::GROUND_Y - 20.0f};
        drop.rect = {ax - 20.0f, drop.pos.y - 20.0f, 40.0f, 40.0f};
        drop.spriteId = "sprite_154";
        drop.items.push_back({"armor_t4", 1});
        drop.items.push_back({"gold", 1});
        drop.items.push_back({"ammo_545", 240});
        drop.items.push_back({"medkit", 1});
        lootBoxes.push_back(drop);
        SpawnEffect({ax, Constants::GROUND_Y - 60.0f},
                    {"sprite_271", "sprite_272"}, 1.0f, 1.6f);

        int contest = RANDOM.Int(2, 3);
        for (int i = 0; i < contest; ++i) {
          Enemy e;
          e.pos = {ax + RANDOM.Float(-260.0f, 260.0f),
                   Constants::GROUND_Y - 20.0f};
          e.patrolLeftX = e.pos.x - 200.0f;
          e.patrolRightX = e.pos.x + 200.0f;
          PopulateEnemyLoadout(e);
          e.faction = Faction::PMC;
          e.state = EnemyState::Alert;
          e.reactionTimer = 0.6f;
          enemies.push_back(e);
        }
        zoneBannerName = "AIRDROP INBOUND - CONTESTED";
        zoneBannerTimer = 3.5f;
      }
    }
  }

  if (!isTutorial && !patrolDone) {
    patrolTimer += dt;
    if (patrolTimer > ActiveMap().raidSeconds * 0.6f) {
      patrolDone = true;
      if (RANDOM.Float() < 0.5f) {
        bool fromLeft = (RANDOM.Float() < 0.5f);
        float px = fromLeft ? 120.0f : Constants::MAP_WIDTH - 120.0f;
        int n = RANDOM.Int(2, 3);
        for (int i = 0; i < n; ++i) {
          Enemy e;
          e.pos = {px + i * 45.0f * (fromLeft ? 1.0f : -1.0f),
                   Constants::GROUND_Y - 20.0f};
          e.patrolLeftX = 120.0f;
          e.patrolRightX = Constants::MAP_WIDTH - 120.0f;
          PopulateEnemyLoadout(e);
          e.rank = EnemyRank::EliteScav;
          e.faction = Faction::PMC;
          e.spriteBody = "sprite_205";
          e.patrolDir = fromLeft ? 1 : -1;
          e.facingDir = e.patrolDir;
          enemies.push_back(e);
        }
        zoneBannerName = "HOSTILE PATROL SQUAD DETECTED";
        zoneBannerTimer = 3.5f;
      }
    }
  }

  if (exitChangeIdx >= 0 && !exitChangeDone &&
      exitChangeIdx < (int)extraExits.size()) {
    float elapsed = ActiveMap().raidSeconds - raidTimeLeft;
    if (!exitChangeWarned && elapsed > exitChangeAt - 30.0f) {
      exitChangeWarned = true;
      zoneBannerName = "PAID EXFIL CLOSING IN 30s";
      zoneBannerTimer = 5.0f;
    }
    if (elapsed > exitChangeAt) {
      exitChangeDone = true;
      extraExits[exitChangeIdx].unlocked = false;
      extraExits[exitChangeIdx].type = ExtractType::Beacon;
      extraExits[exitChangeIdx].name = "EXFIL (CLOSED)";
      zoneBannerName = "PAID EXFIL IS NOW CLOSED";
      zoneBannerTimer = 4.0f;
    }
  }

  for (int z = 0; z < ActiveMap().zoneCount; ++z) {
    zoneHeat[z] = std::max(0.0f, zoneHeat[z] - 0.05f * dt);
    if (reinforceCooldown[z] > 0.0f)
      reinforceCooldown[z] -= dt;
  }
  if (reinforceMarkerTimer > 0.0f)
    reinforceMarkerTimer -= dt;

  if (reinforceWarnTimer > 0.0f) {
    reinforceWarnTimer -= dt;
    if (reinforceWarnTimer <= 0.0f && reinforceWarnZone >= 0) {
      SpawnReinforcement(reinforceWarnZone);
      reinforceWarnZone = -1;
    }
  } else if (!isTutorial) {
    for (int z = 0; z < ActiveMap().zoneCount; ++z) {
      if (zoneHeat[z] > 3.0f && reinforceCooldown[z] <= 0.0f &&
          reinforceWavesLeft > 0) {
        reinforceWarnZone = z;
        reinforceWarnTimer = 4.0f;
        reinforceCooldown[z] = 45.0f;
        --reinforceWavesLeft;
        zoneHeat[z] *= 0.5f;
        const ZoneDef &zd = ActiveMap().zones[z];
        reinforceMarker = {(zd.startX + zd.endX) * 0.5f,
                           Constants::GROUND_Y - 40.0f};
        reinforceMarkerTimer = 6.0f;
        zoneBannerName = "REINFORCEMENTS INBOUND";
        zoneBannerTimer = 4.0f;
        break;
      }
    }
  }

  for (auto &d : doors) {
    float diff = d.targetAngle - d.angle;
    float step = 120.0f * dt;
    if (std::fabs(diff) <= step)
      d.angle = d.targetAngle;
    else
      d.angle += (diff > 0 ? step : -step);
  }
  if (ActionPressed(ACT_UNSTUCK) && unstuckCooldown <= 0.0f) {

    float safeX = 150.0f;
    for (float tx = 150.0f; tx < Constants::MAP_WIDTH - 150.0f; tx += 40.0f) {
      Rectangle probe = {tx - Constants::PLAYER_RADIUS,
                         Constants::GROUND_Y - Constants::PLAYER_RADIUS * 2.0f,
                         Constants::PLAYER_RADIUS * 2.0f,
                         Constants::PLAYER_RADIUS * 2.0f};
      bool blocked = false;
      for (size_t pi = 1; pi < platforms.size() && !blocked; ++pi)
        if (CheckCollisionRecs(probe, platforms[pi].rect))
          blocked = true;
      for (const auto &bx : lootBoxes)
        if (!blocked && CheckCollisionRecs(probe, bx.rect))
          blocked = true;
      for (const auto &c : coverObjects)
        if (!blocked && c.alive && CheckCollisionRecs(probe, c.rect))
          blocked = true;
      for (const auto &d : doors)
        if (!blocked && d.BlocksNow() &&
            CheckCollisionRecs(probe, d.SolidRect()))
          blocked = true;
      if (!blocked) {
        safeX = tx;
        break;
      }
    }
    playerPos = {safeX, Constants::GROUND_Y - Constants::PLAYER_RADIUS};
    playerVel = {0.0f, 0.0f};
    unstuckCooldown = 3.0f;
  }

  for (auto &b : bullets) {
    if (!b.alive)
      continue;
    Vector2 prevPos = b.pos;
    b.pos += b.dir * b.speed * dt;
    b.lifetime -= dt;
    if (b.lifetime <= 0.0f || b.pos.x < 0 || b.pos.x > Constants::MAP_WIDTH) {
      b.alive = false;
      continue;
    }

    bool hitCover = false;
    for (const auto &plat : platforms) {
      if (CheckCollisionPointRec(b.pos, plat.rect)) {
        hitCover = true;
        break;
      }
    }

    if (!hitCover) {
      for (auto &c : coverObjects) {
        if (!c.alive || !CheckCollisionPointRec(b.pos, c.rect))
          continue;
        hitCover = true;
        c.hp -= b.damage;

        SpawnEffect(b.pos, {"sprite_320"}, 0.12f, 1.2f);
        if (c.hp <= 0.0f) {
          c.alive = false;
          if (c.isExplosive) {
            Vector2 ep = {c.rect.x + c.rect.width * 0.5f,
                          c.rect.y + c.rect.height * 0.5f};
            SpawnEffect(
                ep, {"sprite_177", "sprite_178", "sprite_179", "sprite_180"},
                0.5f, 1.4f);
            for (auto &e : enemies) {
              if (!e.alive)
                continue;
              float d = Vector2Distance(e.pos, ep);
              if (d < c.explosionRadius) {
                e.health -= EnemyDamageAfterArmor(
                    e, c.explosionDamage * (1.0f - d / c.explosionRadius), 0.0f,
                    0.5f);
                e.hurtTimer = 0.3f;
                if (e.health <= 0.0f) {
                  e.alive = false;
                  RegisterKill(e);
                }
              }
            }
            float pd = Vector2Distance(playerPos, ep);
            if (pd < c.explosionRadius)
              medical.ApplyDamage(ArmoredDamage(
                  c.explosionDamage * (1.0f - pd / c.explosionRadius) * 0.8f));
          } else {
            SpawnEffect({c.rect.x + c.rect.width * 0.5f, c.rect.y},
                        {"sprite_266", "sprite_320"}, 0.3f, 1.0f);
          }
        }
        break;
      }
    }

    if (!hitCover) {
      for (const auto &d : doors) {
        if (d.BlocksNow() && CheckCollisionPointRec(b.pos, d.SolidRect())) {
          hitCover = true;
          SpawnEffect(b.pos, {"sprite_320"}, 0.12f, 1.2f);
          break;
        }
      }
    }
    if (hitCover) {
      b.alive = false;
      SpawnEffect(b.pos, {"sprite_320"}, 0.15f, 1.4f);
      continue;
    }

    if (b.isEnemy) {

      if (b.shooterFaction >= 0) {
        bool consumed = false;
        for (auto &oe : enemies) {
          if (!oe.alive || (int)oe.faction == b.shooterFaction)
            continue;
          if (SegmentHitsCircle(prevPos, b.pos, oe.pos, oe.radius)) {
            b.alive = false;
            oe.health -= EnemyDamageAfterArmor(oe, b.damage, b.armorPen);
            oe.hurtTimer = 0.3f;
            if (oe.state == EnemyState::Patrol) {
              oe.state = EnemyState::Alert;
              oe.reactionTimer = 0.1f;
            }
            SpawnEffect(oe.pos, {"sprite_316"}, 0.3f, 0.25f);
            if (oe.health <= 0.0f) {

              oe.alive = false;
              Corpse c;
              c.pos = oe.pos;
              c.flipX = (oe.facingDir < 0);
              c.scale = (oe.rank == EnemyRank::Boss) ? 1.0f : 0.85f;
              c.sprite =
                  (oe.rank == EnemyRank::Boss) ? "sprite_116" : "sprite_194";
              c.loot = oe.lootTable;
              corpses.push_back(c);
            }
            consumed = true;
            break;
          }
        }
        if (consumed)
          continue;
      }
      if (SegmentHitsCircle(prevPos, b.pos, playerPos,
                            Constants::PLAYER_RADIUS)) {
        b.alive = false;

        float relY = (b.pos.y - playerPos.y) / Constants::VISUAL_HALF_HEIGHT;
        BodyLimb hitLimb = LimbFromRelativeY(relY);

        float protection = 0.0f;
        if (hitLimb == BodyLimb::Head) {
          if (loadout.helmet.itemId != "")
            protection =
                ItemDatabase::Get().GetDef(loadout.helmet.itemId).armorValue *
                Constants::ARMOR_DAMAGE_REDUCTION;
        } else if (loadout.armor.itemId != "") {
          protection =
              ItemDatabase::Get().GetDef(loadout.armor.itemId).armorValue *
              Constants::ARMOR_DAMAGE_REDUCTION;
        }
        float finalDmg =
            std::max(Constants::MIN_BULLET_DAMAGE, b.damage - protection);
        medical.ApplyDamage(finalDmg, hitLimb);

        lastAttackerPos = b.pos - b.dir * 200.0f;
        damageDirTimer = 1.5f;

        SpawnEffect(playerPos, {"sprite_316"}, 0.35f, 0.28f);
      }
    } else {
      for (auto &e : enemies) {
        if (!e.alive)
          continue;
        if (SegmentHitsCircle(prevPos, b.pos, e.pos, e.radius)) {
          b.alive = false;

          float visualHalfHeight = (e.rank == EnemyRank::Boss) ? 86.0f : 38.0f;
          float relY = (b.pos.y - e.pos.y) / visualHalfHeight;
          bool isHeadshot = relY < -0.6f;

          float base = EnemyDamageAfterArmor(e, b.damage, b.armorPen);
          float dmg =
              base * (isHeadshot ? Constants::HEADSHOT_DAMAGE_MULT : 1.0f);

          if (e.faction == playerFaction && !playerBetrayed && dmg > 5.0f) {
            if (betrayalGrace > 0.0f) {
              playerBetrayed = true;
              friendlyFireMsg = 3.0f;
            } else {
              betrayalGrace = 3.0f;
              friendlyFireMsg = 2.0f;
            }
          }
          e.angeredByPlayer = true;
          e.health -= dmg;
          SpawnEffect(e.pos, {"sprite_316"}, 0.35f, 0.28f);
          e.hurtTimer = 0.3f;

          if (e.state == EnemyState::Patrol) {
            e.state = EnemyState::Alert;
            e.reactionTimer = RANDOM.Float(0.1f, 0.25f);
          }
          if (e.health <= 0.0f) {
            e.alive = false;
            SpawnEffect(e.pos, {"sprite_316"}, 0.4f, 0.45f);
            RegisterKill(e);
          }
          break;
        }
      }
    }
  }
  bullets.erase(std::remove_if(bullets.begin(), bullets.end(),
                               [](const Bullet &b) { return !b.alive; }),
                bullets.end());

  for (auto &e : enemies) {
    if (!e.alive)
      continue;

    if (e.timer > 0.0f)
      e.timer -= dt;
    if (e.shootCooldown > 0.0f)
      e.shootCooldown -= dt;
    if (e.hurtTimer > 0.0f)
      e.hurtTimer -= dt;

    e.vel.y += Constants::GRAVITY * dt;
    e.pos.y += e.vel.y * dt;
    e.isGrounded = false;

    for (const auto &plat : platforms) {
      if (ResolveLanding(e.pos.x, e.pos.y, e.radius, e.vel.y, dt, plat.rect)) {
        e.vel.y = 0.0f;
        e.isGrounded = true;
      }
    }
    for (const auto &box : lootBoxes) {
      if (ResolveLanding(e.pos.x, e.pos.y, e.radius, e.vel.y, dt, box.rect)) {
        e.vel.y = 0.0f;
        e.isGrounded = true;
      }
    }

    float distToPlayer = Vector2Distance(e.pos, playerPos);

    bool sameFaction = (e.faction == playerFaction);
    bool isHostile = (!sameFaction) || playerBetrayed || e.angeredByPlayer;

    float toPlayerX = playerPos.x - e.pos.x;
    bool playerInFront = (toPlayerX * (float)e.facingDir) >= 0.0f;
    float angleOk = playerInFront || (std::fabs(toPlayerX) < 40.0f);

    float viewRange = Constants::ENEMY_VIEW_RANGE;
    for (const auto &sm : smokes) {
      if (Vector2Distance(playerPos, sm.pos) < sm.radius ||
          Vector2Distance(e.pos, sm.pos) < sm.radius) {
        viewRange *= 0.4f;
        break;
      }
    }
    bool canSee = isHostile && angleOk && distToPlayer < viewRange;
    if (canSee)
      e.detectionMeter = std::min(1.0f, e.detectionMeter + 1.2f * dt);
    else
      e.detectionMeter = std::max(0.0f, e.detectionMeter - 2.0f * dt);

    float idealMin = (e.rank == EnemyRank::NormalScav)  ? 70.0f
                     : (e.rank == EnemyRank::EliteScav) ? 190.0f
                                                        : 230.0f;
    float idealMax = Constants::ENEMY_SHOOT_RANGE;

    float aggr = e.aggressiveness;
    idealMin *= (1.3f - aggr * 0.8f);
    idealMax *= (0.75f + aggr * 0.35f);

    float appliedDx = 0.0f;

    switch (e.state) {
    case EnemyState::Patrol: {
      float patrolSpeed = e.speed * Constants::ENEMY_PATROL_SPEED_MULT;
      float dx = e.patrolDir * patrolSpeed * dt;
      e.pos.x += dx;
      appliedDx = dx;
      e.facingDir = e.patrolDir;
      if (e.pos.x <= e.patrolLeftX) {
        e.patrolDir = 1;
      }
      if (e.pos.x >= e.patrolRightX) {
        e.patrolDir = -1;
      }

      if (e.detectionMeter >= 1.0f) {
        e.state = EnemyState::Alert;
        e.reactionTimer = RANDOM.Float(0.15f, 0.45f);
      }
      break;
    }
    case EnemyState::Alert: {

      e.facingDir = (playerPos.x >= e.pos.x) ? 1 : -1;
      e.reactionTimer -= dt;
      if (!isHostile || distToPlayer > Constants::ENEMY_VIEW_RANGE * 1.4f) {
        e.state = EnemyState::Patrol;
      } else if (e.reactionTimer <= 0.0f) {
        e.state = EnemyState::Engage;
        e.strafeTimer = RANDOM.Float(0.5f, 1.2f);
      }
      break;
    }
    case EnemyState::Engage: {

      {
        int wantFacing = (playerPos.x >= e.pos.x) ? 1 : -1;
        if (wantFacing != e.facingDir) {
          e.facingDir = wantFacing;
          e.fireDelayTimer = 0.0f;
        } else {
          e.fireDelayTimer += dt;
        }
      }

      if (distToPlayer > idealMax) {

        float dirX = (playerPos.x > e.pos.x) ? 1.0f : -1.0f;
        float dx = dirX * e.speed * dt;
        e.pos.x += dx;
        appliedDx = dx;
      } else if (distToPlayer < idealMin) {

        float dirX = (playerPos.x > e.pos.x) ? -1.0f : 1.0f;
        float dx = dirX * e.speed * 0.8f * dt;
        e.pos.x += dx;
        appliedDx = dx;
      } else {

        e.strafeTimer -= dt;
        if (e.strafeTimer <= 0.0f) {
          e.strafeDir *= -1.0f;
          e.strafeTimer = RANDOM.Float(0.6f, 1.4f);
        }
        float dx = e.strafeDir * e.speed * 0.35f * dt;

        float nextX = e.pos.x + dx;
        if (nextX >= e.patrolLeftX && nextX <= e.patrolRightX) {
          e.pos.x = nextX;
          appliedDx = dx;
        }
      }

      if (e.healCooldown > 0.0f)
        e.healCooldown -= dt;
      if (e.isHealing) {
        e.healTimer -= dt;

        float away = (playerPos.x > e.pos.x) ? -1.0f : 1.0f;
        float dxh = away * e.speed * 0.5f * dt;
        if (e.pos.x + dxh > e.patrolLeftX && e.pos.x + dxh < e.patrolRightX) {
          e.pos.x += dxh;
          appliedDx = dxh;
        }
        if (e.hurtTimer > 0.25f) {
          e.isHealing = false;
          e.healCooldown = 5.0f;
        } else if (e.healTimer <= 0.0f) {
          e.health = std::min(e.maxHealth, e.health + e.maxHealth * 0.3f);
          e.isHealing = false;
          e.healCooldown = 12.0f;
        }
        break;
      }
      if (e.health < e.maxHealth * 0.3f && e.healCooldown <= 0.0f &&
          RANDOM.Float() < 0.6f) {
        e.isHealing = true;
        e.healTimer = 3.0f;
        break;
      }

      if (e.grenadeCooldown > 0.0f)
        e.grenadeCooldown -= dt;
      if (e.grenadeCooldown <= 0.0f && distToPlayer < 420.0f &&
          distToPlayer > 90.0f) {
        bool blocked = false;
        for (const auto &c : coverObjects) {
          if (!c.alive)
            continue;
          float lo = std::min(e.pos.x, playerPos.x),
                hi = std::max(e.pos.x, playerPos.x);
          if (c.rect.x + c.rect.width > lo && c.rect.x < hi) {
            blocked = true;
            break;
          }
        }
        if (blocked) {
          Vector2 dir = Vector2Normalize(playerPos - e.pos);
          Grenade g;
          g.pos = e.pos;
          g.vel = {dir.x * 430.0f, dir.y * 430.0f - 170.0f};
          g.fuse = 1.6f;
          g.fromEnemy = true;
          g.throwerFaction = (int)e.faction;
          grenades.push_back(g);
          e.grenadeCooldown = RANDOM.Float(9.0f, 15.0f);
        }
      }

      e.flankTimer += dt;
      if (!e.isFlanking && e.flankTimer > 5.0f) {
        e.flankTimer = 0.0f;
        if (RANDOM.Float() < 0.3f) {
          e.isFlanking = true;
          float side = (playerPos.x > e.pos.x) ? 1.0f : -1.0f;
          e.flankTargetX = std::clamp(playerPos.x + side * 230.0f,
                                      e.patrolLeftX, e.patrolRightX);
        }
      }
      if (e.isFlanking) {
        float d2 = e.flankTargetX - e.pos.x;
        if (std::fabs(d2) < 20.0f) {
          e.isFlanking = false;
        } else {
          float dxf = (d2 > 0 ? 1.0f : -1.0f) * e.speed * 1.05f * dt;
          e.pos.x += dxf;
          appliedDx = dxf;
        }
      }

      if (distToPlayer < idealMax && e.shootCooldown <= 0.0f &&
          e.fireDelayTimer >= 0.2f) {
        Vector2 diff = playerPos - e.pos;
        if (Vector2Length(diff) == 0.0f)
          diff = {1.0f, 0.0f};
        Vector2 shootDir = Vector2Normalize(diff);
        const ItemDef &wDef = ItemDatabase::Get().GetDef(e.weaponId);
        bullets.push_back({e.pos, shootDir, Constants::BULLET_SPEED * 0.8f,
                           (float)wDef.damage, Constants::ENEMY_BULLET_LIFETIME,
                           true, true});

        Audio::PlayAt(Audio::SFX_GUN_ENEMY, e.pos.x, playerPos.x,
                      ((e.pos.x - playerPos.x) * playerFacingLerp) < 0.0f,
                      false);

        lastGunshotPos = e.pos;
        gunshotTimer = 2.0f;

        e.shootCooldown = Constants::ENEMY_BULLET_LIFETIME *
                          (1.35f - e.aggressiveness * 0.5f);
        SpawnEffect(e.pos + shootDir * 20.0f, {"sprite_206", "sprite_217"},
                    0.06f, 0.4f);
      }

      if (distToPlayer < Constants::PLAYER_RADIUS + e.radius +
                             Constants::MELEE_HIT_RANGE_PAD &&
          e.timer <= 0.0f) {
        medical.ApplyDamage(ArmoredDamage(e.damage));
        e.timer = Constants::MELEE_HIT_COOLDOWN;
      }

      if (!isHostile || distToPlayer > Constants::ENEMY_VIEW_RANGE * 1.6f) {
        e.state = EnemyState::Patrol;
      }
      break;
    }
    }

    if (appliedDx != 0.0f) {
      for (const auto &plat : platforms)
        ResolveHorizontal(e.pos.x, e.pos.y, e.radius, appliedDx, plat.rect);
      for (const auto &box : lootBoxes)
        ResolveHorizontal(e.pos.x, e.pos.y, e.radius, appliedDx, box.rect);

      for (const auto &c : coverObjects)
        if (c.alive)
          ResolveHorizontal(e.pos.x, e.pos.y, e.radius, appliedDx, c.rect);
      for (const auto &d : doors)
        if (d.BlocksNow())
          ResolveHorizontal(e.pos.x, e.pos.y, e.radius, appliedDx,
                            d.SolidRect());
    }

    {
      float wantLerp = (e.facingDir > 0) ? 1.0f : 0.0f;
      float rate = dt / 0.05f;
      e.facingLerp += (wantLerp - e.facingLerp) * std::min(1.0f, rate);
    }

    e.isMoving = e.isGrounded && std::fabs(appliedDx) > 0.5f;
    if (e.isMoving) {
      e.animTimer += dt;
      const float enemyFrameTime = (e.rank == EnemyRank::Boss) ? 0.14f : 0.12f;
      const int frameCount = (e.rank == EnemyRank::Boss)
                                 ? 8
                                 : (e.rank == EnemyRank::EliteScav ? 4 : 5);
      if (e.animTimer >= enemyFrameTime) {
        e.animTimer = 0.0f;
        e.walkFrame = (e.walkFrame + 1) % frameCount;
      }
    } else {

      if (e.rank == EnemyRank::Boss) {
        e.animTimer += dt;
        if (e.animTimer >= 0.5f) {
          e.animTimer = 0.0f;
          e.walkFrame = (e.walkFrame + 1) % 2;
        }
      } else {
        e.animTimer = 0.0f;
        e.walkFrame = 0;
      }
    }
  }

  for (size_t i = 0; i < enemies.size(); ++i) {
    Enemy &a = enemies[i];
    if (!a.alive || a.state == EnemyState::Engage)
      continue;
    a.targetEnemyIdx = -1;
    for (size_t j = 0; j < enemies.size(); ++j) {
      if (i == j || !enemies[j].alive)
        continue;
      Enemy &b2 = enemies[j];
      if (b2.faction == a.faction)
        continue;
      float d = Vector2Distance(a.pos, b2.pos);
      if (d < Constants::ENEMY_SHOOT_RANGE * 0.8f) {
        a.targetEnemyIdx = (int)j;
        a.facingDir = (b2.pos.x >= a.pos.x) ? 1 : -1;

        if (a.shootCooldown <= 0.0f && RANDOM.Float() < 0.6f) {
          Vector2 diff = b2.pos - a.pos;
          if (Vector2Length(diff) > 0.0f) {
            Vector2 dir = Vector2Normalize(diff);
            const ItemDef &wd = ItemDatabase::Get().GetDef(a.weaponId);
            bullets.push_back(
                {a.pos + dir * 20.0f, dir, Constants::BULLET_SPEED * 0.8f,
                 (float)wd.damage * 0.7f, Constants::ENEMY_BULLET_LIFETIME,
                 true, true, (int)a.faction});

            Audio::PlayAt(Audio::SFX_GUN_ENEMY, a.pos.x, playerPos.x,
                          ((a.pos.x - playerPos.x) * playerFacingLerp) < 0.0f,
                          false);
            a.shootCooldown = Constants::ENEMY_BULLET_LIFETIME * 1.4f;
            lastGunshotPos = a.pos;
            gunshotTimer = 2.0f;
          }
        }
        break;
      }
    }
  }

  for (size_t i = 0; i < enemies.size(); ++i) {
    if (!enemies[i].alive)
      continue;
    for (size_t j = i + 1; j < enemies.size(); ++j) {
      if (!enemies[j].alive)
        continue;
      float minDist = (enemies[i].radius + enemies[j].radius) * 0.9f;
      float dx = enemies[j].pos.x - enemies[i].pos.x;
      float dist = std::fabs(dx);
      if (dist < minDist && dist > 0.001f) {

        float push = (minDist - dist) * 0.5f * (dx > 0 ? 1.0f : -1.0f) *
                     std::min(1.0f, dt * 8.0f);
        enemies[i].pos.x -= push;
        enemies[j].pos.x += push;
      }
    }
  }

  for (auto &gi : groundItems) {
    if (!gi.alive)
      continue;
    if (Vector2Distance(playerPos, gi.pos) < 34.0f) {
      gi.alive = false;
      CollectItem({gi.itemId, 1, 0});
      SpawnEffect(gi.pos, {"sprite_271", "sprite_272", "sprite_257"}, 0.3f,
                  0.6f);
    }
  }
  groundItems.erase(
      std::remove_if(groundItems.begin(), groundItems.end(),
                     [](const GroundItem &g) { return !g.alive; }),
      groundItems.end());

  for (auto &g : grenades) {
    if (!g.alive)
      continue;
    g.vel.y += Constants::GRAVITY * dt;
    g.pos.x += g.vel.x * dt;
    g.pos.y += g.vel.y * dt;
    g.fuse -= dt;

    if (!g.warnPlayed && g.type == ThrowableType::Frag && g.fuse <= 0.15f) {
      g.warnPlayed = true;
      Audio::g_audio.PlayExplosionWarning(g.pos.x, playerPos.x);
    }

    for (const auto &plat : platforms) {
      if (CheckCollisionPointRec(g.pos, plat.rect)) {
        g.pos.y = plat.rect.y - 2.0f;
        g.vel.y = 0.0f;
        g.vel.x *= 0.3f;
        break;
      }
    }

    if (g.fuse <= 0.0f && g.type == ThrowableType::Flash) {

      g.alive = false;
      SpawnEffect(g.pos, {"sprite_271", "sprite_272", "sprite_257"}, 0.35f,
                  1.6f);
      for (auto &e : enemies) {
        if (!e.alive || Vector2Distance(e.pos, g.pos) > 220.0f)
          continue;
        e.detectionMeter = 0.0f;
        e.state = EnemyState::Patrol;
        e.reactionTimer = 2.0f;
        e.fireDelayTimer = -2.0f;
      }

      Audio::PlayAt(Audio::SFX_FLASH, g.pos.x, playerPos.x);
      if (Vector2Distance(playerPos, g.pos) < 220.0f)
        flashScreenTimer = 0.9f;
      continue;
    }
    if (g.fuse <= 0.0f && g.type == ThrowableType::Smoke) {

      g.alive = false;

      Audio::PlayAt(Audio::SFX_SMOKE, g.pos.x, playerPos.x);
      smokes.push_back({g.pos, 150.0f, 4.0f});
      continue;
    }
    if (g.fuse <= 0.0f) {
      g.alive = false;

      Audio::PlayAt(Audio::SFX_EXPLOSION, g.pos.x, playerPos.x);
      const float blastRadius = 130.0f;
      const float blastDamage =
          (float)ItemDatabase::Get().GetDef("grenade").damage;
      SpawnEffect(g.pos,
                  {"sprite_177", "sprite_178", "sprite_179", "sprite_180"},
                  0.5f, 1.3f);

      for (auto &e : enemies) {

        if (!e.alive)
          continue;
        if (g.fromEnemy && (int)e.faction == g.throwerFaction)
          continue;
        float d = Vector2Distance(e.pos, g.pos);
        if (d < blastRadius) {
          float falloff = 1.0f - (d / blastRadius);
          if (!g.fromEnemy)
            e.angeredByPlayer = true;
          e.health -=
              EnemyDamageAfterArmor(e, blastDamage * falloff, 0.0f, 0.5f);
          e.hurtTimer = 0.3f;
          if (e.state == EnemyState::Patrol) {
            e.state = EnemyState::Alert;
            e.reactionTimer = 0.1f;
          }
          if (e.health <= 0.0f) {
            e.alive = false;
            RegisterKill(e);
          }
        }
      }

      float pd = Vector2Distance(playerPos, g.pos);
      if (pd < blastRadius) {
        float falloff = 1.0f - (pd / blastRadius);
        medical.ApplyDamage(ArmoredDamage(blastDamage * falloff * 0.8f));
      }
    }
  }
  grenades.erase(std::remove_if(grenades.begin(), grenades.end(),
                                [](const Grenade &g) { return !g.alive; }),
                 grenades.end());

  for (auto &sm : smokes)
    sm.life -= dt;
  smokes.erase(
      std::remove_if(smokes.begin(), smokes.end(),
                     [](const SmokeCloud &c) { return c.life <= 0.0f; }),
      smokes.end());

  for (auto &ex : extraExits) {
    bool inRange = Vector2Distance(playerPos, ex.pos) < ex.radius;
    bool usable = (ex.type == ExtractType::Paid)     ? (money >= ex.cost)
                  : (ex.type == ExtractType::Beacon) ? ex.unlocked
                                                     : true;
    if (inRange && usable) {
      ex.extracting = true;
      ex.timer += dt;
      if (ex.timer >= Constants::EXTRACT_TIME) {
        if (ex.type == ExtractType::Paid)
          money -= ex.cost;
        FinishExtraction();
        return;
      }
    } else {
      ex.extracting = false;
      ex.timer = 0.0f;
    }
  }

  if (Vector2Distance(playerPos, extractPoint.pos) < extractPoint.radius) {
    extractPoint.extracting = true;
    extractPoint.timer += dt;
    if (extractPoint.timer >= Constants::EXTRACT_TIME) {
      FinishExtraction();
    }
  } else {
    extractPoint.extracting = false;
    extractPoint.timer = 0.0f;
  }

  {
    Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), camera);
    float wantFacing = (mouseWorld.x >= playerPos.x) ? 1.0f : 0.0f;
    float rate = dt / 0.05f;
    playerFacingLerp += (wantFacing - playerFacingLerp) * std::min(1.0f, rate);
  }

  UpdateEffects(dt);
  cameraSmooth =
      Vector2Lerp(cameraSmooth, playerPos, Constants::CAMERA_SMOOTH_FACTOR);
  camera.target = cameraSmooth;
}

void Game2DEngine::UpdateEffects(float dt) {
  for (auto &ef : effects) {
    ef.lifetime -= dt;
    ef.currentFrameTime += dt;
    if (ef.currentFrameTime >= ef.frameDuration) {
      ef.currentFrameTime = 0.0f;
      ef.currentFrameIdx = (ef.currentFrameIdx + 1) % ef.frameCount;
    }
    if (ef.lifetime <= 0.0f)
      ef.alive = false;
  }
  effects.erase(
      std::remove_if(effects.begin(), effects.end(),
                     [](const ParticleEffect &e) { return !e.alive; }),
      effects.end());
}

void Game2DEngine::SpawnEffect(Vector2 pos,
                               std::initializer_list<const char *> frames,
                               float lifetime, float scale) {
  ParticleEffect ef;
  ef.pos = pos;
  ef.frameCount = 0;
  for (const char *f : frames) {
    if (ef.frameCount >= ParticleEffect::MAX_FRAMES)
      break;
    ef.frames[ef.frameCount++] = f;
  }
  if (ef.frameCount == 0)
    return;
  ef.lifetime = lifetime;
  ef.scale = scale;
  ef.alive = true;
  effects.push_back(ef);
}
