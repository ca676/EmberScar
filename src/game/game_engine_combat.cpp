// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Shooting, reloading, damage resolution, reinforcements and the player
// interaction verbs (looting, doors, medical item casts).

#include "game/game_engine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

float Game2DEngine::EnemyDamageAfterArmor(const Enemy &e, float raw, float pen,
                                          float blastFactor) {
  float eff = e.armorValue * (1.0f - pen) * blastFactor;
  return std::max(Constants::MIN_BULLET_DAMAGE, raw - eff);
}

float Game2DEngine::ArmoredDamage(float raw) const {
  Audio::g_audio.Play(Audio::SFX_HIT);
  float protection = 0.0f;
  if (loadout.armor.itemId != "")
    protection = ItemDatabase::Get().GetDef(loadout.armor.itemId).armorValue *
                 Constants::ARMOR_DAMAGE_REDUCTION;
  return std::max(Constants::MIN_BULLET_DAMAGE, raw - protection);
}

void Game2DEngine::SpawnReinforcement(int zoneIdx) {
  if (zoneIdx < 0 || zoneIdx >= ActiveMap().zoneCount)
    return;
  const ZoneDef &zd = ActiveMap().zones[zoneIdx];
  bool fromLeft = (playerPos.x > (zd.startX + zd.endX) * 0.5f);
  float sx = fromLeft ? zd.startX + 40.0f : zd.endX - 40.0f;
  int n = RANDOM.Int(2, 3);
  for (int i = 0; i < n; ++i) {
    Enemy e;
    e.pos = {std::clamp(sx + i * 40.0f * (fromLeft ? 1.0f : -1.0f), 60.0f,
                        Constants::MAP_WIDTH - 60.0f),
             Constants::GROUND_Y - 20.0f};
    e.patrolLeftX = zd.startX + 20.0f;
    e.patrolRightX = zd.endX - 20.0f;
    PopulateEnemyLoadout(e);
    e.state = EnemyState::Alert;
    e.reactionTimer = RANDOM.Float(0.5f, 1.2f);
    e.detectionMeter = 1.0f;
    enemies.push_back(e);
  }
  zoneBannerName = "REINFORCEMENTS ARRIVED";
  zoneBannerTimer = 2.5f;
}

void Game2DEngine::RegisterKill(Enemy &e) {
  ++raidKills;

  raidFarthestKill =
      std::max(raidFarthestKill, Vector2Distance(playerPos, e.pos));

  if (e.faction == Faction::PMC)
    ++reputationPMC;
  else if (e.faction == Faction::SCAV)
    ++reputationSCAV;
  for (auto &ms : missions)
    if (ms.type == Mission::Type::KillAny && !ms.complete)
      ms.progress = std::min(ms.target, ms.progress + 1);
  if (e.rank == EnemyRank::Boss && achievements.size() > 3 &&
      !achievements[3]) {
    achievements[3] = true;
    achievePopup = "ACHIEVEMENT: Boss Slayer";
    achievePopupTimer = 4.0f;
  }
  Corpse c;
  c.pos = e.pos;
  c.flipX = (e.facingDir < 0);
  c.scale = (e.rank == EnemyRank::Boss) ? 1.0f : 0.85f;
  c.sprite = (e.rank == EnemyRank::Boss) ? "sprite_116" : "sprite_194";
  c.loot = e.lootTable;
  corpses.push_back(c);
}

void Game2DEngine::HandleShooting(float dt) {

  (void)dt;
  if (!ActionDown(ACT_FIRE) || fireTimer > 0.0f)
    return;
  const ItemDef &wDef =
      ItemDatabase::Get().GetDef(loadout.primaryWeapon.itemId);

  if (loadout.primaryWeapon.currentAmmo <= 0) {
    ReloadWeapon();
    return;
  }

  Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), camera);
  Vector2 diff = mouseWorld - playerPos;
  if (Vector2Length(diff) == 0.0f)
    diff = {1.0f, 0.0f};
  Vector2 dir = Vector2Normalize(diff);

  float spreadDeg = wDef.spreadBase + spreadAccum;

  if (medical.energy <= 0.0f)
    spreadDeg *= 1.6f;
  float off = RANDOM.Float(-spreadDeg, spreadDeg) * DEG2RAD;
  float rec = currentRecoil * DEG2RAD * -0.6f;
  float ca = cosf(off + rec), sa = sinf(off + rec);
  Vector2 sdir = {dir.x * ca - dir.y * sa, dir.x * sa + dir.y * ca};

  bool apLoaded = (loadedAmmoType == "ammo_545_ap");
  float dmg = (float)wDef.damage * (apLoaded ? 0.9f : 1.0f);
  Bullet nb;
  nb.pos = playerPos + sdir * Constants::BULLET_SPAWN_OFFSET;
  nb.dir = sdir;
  nb.speed = Constants::BULLET_SPEED;
  nb.damage = dmg;
  nb.lifetime = Constants::BULLET_LIFETIME;
  nb.alive = true;
  nb.isEnemy = false;
  nb.armorPen = apLoaded ? 0.65f : 0.0f;
  bullets.push_back(nb);

  Audio::g_audio.Play(Audio::SFX_GUN_PLAYER);
  AddHeat(playerPos.x, 0.5f);
  spreadAccum = std::min(spreadAccum + wDef.spreadIncrement, 7.0f);
  currentRecoil = std::min(currentRecoil + wDef.recoilKick, 9.0f);
  loadout.primaryWeapon.currentAmmo--;
  fireTimer = wDef.fireRate;

  SpawnEffect(playerPos + dir * Constants::MUZZLE_FLASH_OFFSET,
              {"sprite_206", "sprite_217"}, 0.06f, 0.4f);
}

void Game2DEngine::ReloadWeapon() {
  const ItemDef &wDef =
      ItemDatabase::Get().GetDef(loadout.primaryWeapon.itemId);

  std::string want = useApAmmo ? "ammo_545_ap" : "ammo_545";
  if (BackpackCount(want) <= 0) {
    std::string alt = useApAmmo ? "ammo_545" : "ammo_545_ap";
    if (BackpackCount(alt) <= 0)
      return;
    want = alt;
    useApAmmo = (want == "ammo_545_ap");
  }

  if (want != loadedAmmoType && loadout.primaryWeapon.currentAmmo > 0) {
    bool merged = false;
    for (auto &it : loadout.backpack)
      if (it.itemId == loadedAmmoType) {
        it.count += loadout.primaryWeapon.currentAmmo;
        merged = true;
        break;
      }
    if (!merged)
      loadout.backpack.push_back(
          {loadedAmmoType, loadout.primaryWeapon.currentAmmo, 0});
    loadout.primaryWeapon.currentAmmo = 0;
  }

  int needed = wDef.maxAmmo - loadout.primaryWeapon.currentAmmo;
  if (needed <= 0)
    return;

  for (auto &item : loadout.backpack) {
    if (item.itemId == want && item.count > 0) {
      int take = std::min(needed, item.count);
      loadout.primaryWeapon.currentAmmo += take;
      item.count -= take;
      loadedAmmoType = want;
      break;
    }
  }
  loadout.backpack.erase(
      std::remove_if(loadout.backpack.begin(), loadout.backpack.end(),
                     [](const ItemStack &s) { return s.count <= 0; }),
      loadout.backpack.end());
}

void Game2DEngine::CollectItem(const ItemStack &it) {
  loadout.backpack.push_back(it);
  const ItemDef &def = ItemDatabase::Get().GetDef(it.itemId);

  Audio::g_audio.Play(def.value >= 1000 ? Audio::SFX_LOOT_RARE
                                        : Audio::SFX_LOOT);
  raidLootValue += def.value * it.count;

  if (def.value > raidBestItemValue) {
    raidBestItemValue = def.value;
    raidBestItemName = def.name;
  }
  if (def.category == ItemCategory::Armor) {
    float curVal =
        (loadout.armor.itemId != "")
            ? ItemDatabase::Get().GetDef(loadout.armor.itemId).armorValue
            : -1.0f;
    if (def.armorValue > curVal)
      loadout.armor = {it.itemId, 1, 0};
  } else if (def.category == ItemCategory::Helmet) {
    float curVal =
        (loadout.helmet.itemId != "")
            ? ItemDatabase::Get().GetDef(loadout.helmet.itemId).armorValue
            : -1.0f;
    if (def.armorValue > curVal)
      loadout.helmet = {it.itemId, 1, 0};
  }
}

bool Game2DEngine::ConsumeFromBackpack(const std::string &id) {
  for (size_t i = 0; i < loadout.backpack.size(); ++i) {
    if (loadout.backpack[i].itemId == id && loadout.backpack[i].count > 0) {
      if (--loadout.backpack[i].count <= 0)
        loadout.backpack.erase(loadout.backpack.begin() + i);
      return true;
    }
  }
  return false;
}

void Game2DEngine::HandleInteractions() {

  auto throwAt = [&](ThrowableType tt) {
    Vector2 world = GetScreenToWorld2D(GetMousePosition(), camera);
    Vector2 d = Vector2Normalize(world - playerPos);
    if (Vector2Length(d) == 0.0f)
      d = {1.0f, 0.0f};
    Grenade g;
    g.pos = playerPos;
    g.vel = {d.x * 520.0f, d.y * 520.0f - 160.0f};
    g.fuse = 1.6f;
    g.type = tt;
    grenades.push_back(g);
  };
  if (ActionPressed(ACT_THROW_FLASH) && ConsumeFromBackpack("flashbang"))
    throwAt(ThrowableType::Flash);
  if (ActionPressed(ACT_THROW_SMOKE) && ConsumeFromBackpack("smoke"))
    throwAt(ThrowableType::Smoke);
  if (ActionPressed(ACT_THROW_FRAG) && ConsumeFromBackpack("grenade")) {
    Vector2 world = GetScreenToWorld2D(GetMousePosition(), camera);
    Vector2 dir = Vector2Normalize(world - playerPos);
    if (Vector2Length(dir) == 0.0f)
      dir = {1.0f, 0.0f};
    Grenade g;
    g.pos = playerPos;
    g.vel = {dir.x * 520.0f, dir.y * 520.0f - 160.0f};
    g.fuse = 1.6f;
    g.type = ThrowableType::Frag;
    grenades.push_back(g);
    if (isTutorial && tutorialStep == 2)
      ++tutorialStep;
  }
  if (ActionPressed(ACT_USE_BANDAGE))
    StartCastMedical("bandage");
  if (ActionPressed(ACT_USE_MEDKIT))
    StartCastMedical("medkit");
  if (ActionPressed(ACT_USE_SPLINT))
    StartCastMedical("splint");
  if (ActionPressed(ACT_USE_PAINKILLER))
    StartCastMedical("painkiller");
  if (ActionPressed(ACT_USE_RATION))
    StartCastMedical("ration");
  if (ActionPressed(ACT_USE_WATER))
    StartCastMedical("water");
  if (ActionPressed(ACT_RELOAD))
    ReloadWeapon();

  if (ActionPressed(ACT_INTERACT)) {
    bool interacted = false;

    if (!interacted && BackpackCount("extraction_beacon") > 0) {
      for (auto &ex : extraExits) {
        if (ex.type == ExtractType::Beacon && !ex.unlocked &&
            Vector2Distance(playerPos, ex.pos) < 160.0f) {
          ConsumeFromBackpack("extraction_beacon");
          ex.unlocked = true;
          zoneBannerName = "BEACON ACTIVE - EXFIL OPEN";
          zoneBannerTimer = 3.0f;
          SpawnEffect(ex.pos, {"sprite_271", "sprite_272"}, 0.8f, 1.4f);
          interacted = true;
          break;
        }
      }
    }

    for (auto &d : doors) {
      if (interacted)
        break;
      if (Vector2Distance(playerPos, d.pos) < 70.0f) {
        d.isOpen = !d.isOpen;
        d.targetAngle = d.isOpen ? 90.0f : 0.0f;
        interacted = true;
      }
    }

    for (auto &io : interactives) {
      if (interacted || io.isActive)
        continue;
      if (io.type == "alarm" && Vector2Distance(playerPos, io.pos) < 70.0f) {
        io.isActive = true;
        for (auto &e : enemies) {
          if (!e.alive)
            continue;
          e.state = EnemyState::Alert;
          e.reactionTimer = RANDOM.Float(0.3f, 1.2f);
          e.detectionMeter = 1.0f;
        }
        LootBox drop;
        drop.pos = {io.pos.x + 60.0f, Constants::GROUND_Y - 20.0f};
        drop.rect = {drop.pos.x - 20.0f, drop.pos.y - 20.0f, 40.0f, 40.0f};
        drop.spriteId = "sprite_152";
        drop.items.push_back({"armor_t4", 1});
        drop.items.push_back({"ammo_545", 180});
        drop.items.push_back({"medkit", 1});
        lootBoxes.push_back(drop);
        zoneBannerName = "ALARM TRIPPED - SUPPLIES INBOUND";
        zoneBannerTimer = 3.0f;
        SpawnEffect(io.pos, {"sprite_271", "sprite_272"}, 0.6f, 1.4f);
        interacted = true;
      }
    }

    for (auto &e : enemies) {
      if (!e.alive || interacted)
        continue;
      float dx = playerPos.x - e.pos.x;
      bool behind = (dx * (float)e.facingDir) < 0.0f;
      if (behind && std::fabs(dx) < 55.0f &&
          std::fabs(playerPos.y - e.pos.y) < 50.0f) {
        e.alive = false;

        SpawnEffect(e.pos, {"sprite_316"}, 0.5f, 0.7f);
        SpawnEffect(e.pos, {"sprite_271", "sprite_272", "sprite_257"}, 0.5f,
                    1.1f);
        RegisterKill(e);
        interacted = true;
      }
    }
    for (auto &box : lootBoxes) {
      if (!box.isOpened && Vector2Distance(playerPos, box.pos) <
                               Constants::LOOT_INTERACT_RADIUS) {
        box.isOpened = true;

        {
          int hz = ZoneAtX(box.pos.x);
          float bonus = std::min(0.20f, zoneHeat[hz] * 0.05f);
          if (bonus > 0.0f && RANDOM.Float() < bonus) {
            static const char *rare[] = {"armor_t4", "gold", "medkit",
                                         "ammo_545_ap"};
            box.items.push_back({rare[RANDOM.Int(0, 3)], 1});
            zoneBannerName = "HIGH-HEAT CACHE - EXTRA LOOT";
            zoneBannerTimer = 2.0f;
          }
        }
        AddHeat(box.pos.x, 1.0f);
        if (isTutorial && tutorialStep == 3)
          ++tutorialStep;
        for (const auto &it : box.items)
          CollectItem(it);
        box.items.clear();
        interacted = true;
        break;
      }
    }

    if (!interacted) {
      for (auto &c : corpses) {
        if (!c.looted && !c.loot.empty() &&
            Vector2Distance(playerPos, c.pos) <
                Constants::LOOT_INTERACT_RADIUS) {
          c.looted = true;
          if (isTutorial && tutorialStep == 3)
            ++tutorialStep;
          for (const auto &it : c.loot)
            CollectItem(it);
          c.loot.clear();
          break;
        }
      }
    }
  }
}

void Game2DEngine::StartCastMedical(const std::string &type) {
  auto it = std::find_if(
      loadout.backpack.begin(), loadout.backpack.end(),
      [&](const ItemStack &s) { return s.itemId == type && s.count > 0; });
  if (it != loadout.backpack.end()) {
    const ItemDef &def = ItemDatabase::Get().GetDef(type);
    castMaxTime = def.castTime;
    castTimer = def.castTime;
    castingAction = type;
    it->count--;
    if (it->count <= 0)
      loadout.backpack.erase(it);
  }
}

void Game2DEngine::CompleteCastAction() {
  if (castingAction == "bandage") {
    for (auto &l : medical.limbs)
      l.isBleeding = false;
  } else if (castingAction == "medkit") {
    usedMedkitThisRaid = true;

    LimbState *worst = nullptr;
    float worstFrac = 1.0f;
    for (auto &l : medical.limbs) {
      float f = l.hp / l.maxHp;
      if (f < worstFrac) {
        worstFrac = f;
        worst = &l;
      }
    }
    if (worst)
      worst->hp =
          std::min(worst->maxHp, worst->hp + Constants::MEDKIT_HEAL_AMOUNT);
  } else if (castingAction == "splint") {
    for (auto &l : medical.limbs)
      l.isFractured = false;
  } else if (castingAction == "painkiller") {
    medical.painkillerTimer = Constants::PAINKILLER_DURATION;
  } else if (castingAction == "ration") {

    medical.energy = std::min(100.0f, medical.energy + 40.0f);
  } else if (castingAction == "water") {

    medical.hydration = std::min(100.0f, medical.hydration + 40.0f);
  }
  castingAction = "";
}
