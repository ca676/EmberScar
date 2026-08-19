// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// All rendering for the raid screen: world, entities, HUD and overlays.
// Draw code never mutates simulation state.

#include "game/game_engine.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

void Game2DEngine::Draw(const SpriteAtlas &atlas) {
  BeginMode2D(camera);

  constexpr float CULL_MARGIN = 180.0f;
  const float viewHalf = Constants::SCREEN_WIDTH * 0.5f / camera.zoom;
  const float viewL = camera.target.x - viewHalf - CULL_MARGIN;
  const float viewR = camera.target.x + viewHalf + CULL_MARGIN;
  auto visible = [viewL, viewR](float x) { return x >= viewL && x <= viewR; };
  auto spanVisible = [viewL, viewR](float x0, float x1) {
    return x1 >= viewL && x0 <= viewR;
  };

  for (const auto &gd : groundDecor) {
    if (!visible(gd.pos.x))
      continue;
    atlas.DrawFrame(gd.sprite, gd.pos, gd.scale);
  }

  static const char *groundTiles[] = {"sprite_58", "sprite_59", "sprite_60",
                                      "sprite_61", "sprite_62", "sprite_63",
                                      "sprite_64", "sprite_65", "sprite_66"};
  constexpr int groundTileCount = 9;

  for (size_t pi = 0; pi < platforms.size(); ++pi) {
    const auto &plat = platforms[pi];
    const float platL = plat.rect.x;
    const float platR = plat.rect.x + plat.rect.width;
    if (!spanVisible(platL, platR))
      continue;
    DrawRectangleRec(plat.rect, DARKGRAY);
    DrawRectangleLinesEx(plat.rect, 2, GRAY);
    const float tileW =
        (pi == 0) ? 48.0f
                  : std::max(1.0f, atlas.GetFrame(plat.tileSprite).width);
    const float tileY =
        (pi == 0) ? plat.rect.y + 12.0f : plat.rect.y + plat.rect.height * 0.5f;
    int slot = (viewL > platL) ? (int)((viewL - platL) / tileW) : 0;
    for (float x = platL + slot * tileW; x < platR && x <= viewR;
         x += tileW, ++slot) {
      atlas.DrawFrame((pi == 0) ? groundTiles[slot % groundTileCount]
                                : std::string_view(plat.tileSprite),
                      {x + tileW * 0.5f, tileY});
    }
  }

  float t = (float)GetTime();
  for (const auto &gi : groundItems) {
    if (!gi.alive || !visible(gi.pos.x))
      continue;
    float bob = sinf(t * 2.2f + gi.bobPhase) * 4.0f;
    atlas.DrawFrame(gi.sprite, {gi.pos.x, gi.pos.y + bob}, 0.8f);
  }

  for (const auto &c : coverObjects) {
    if (!c.alive || !spanVisible(c.rect.x, c.rect.x + c.rect.width))
      continue;
    float frac = c.hp / c.maxHp;
    Color tint = (frac < 0.33f) ? Color{170, 140, 120, 255} : WHITE;
    if (c.isExplosive)
      tint = (frac < 0.33f) ? Color{255, 150, 120, 255} : WHITE;
    atlas.DrawFrame(
        c.sprite,
        {c.rect.x + c.rect.width * 0.5f, c.rect.y + c.rect.height * 0.5f}, 1.0f,
        false, tint);
    if (frac < 1.0f) {
      DrawRectangle((int)c.rect.x, (int)c.rect.y - 8, (int)c.rect.width, 3,
                    Fade(BLACK, 0.6f));
      DrawRectangle((int)c.rect.x, (int)c.rect.y - 8,
                    (int)(c.rect.width * frac), 3,
                    c.isExplosive ? ORANGE : LIGHTGRAY);
    }
  }

  for (const auto &d : doors) {
    if (!visible(d.pos.x))
      continue;
    // Renamed from `t`: the enclosing function already has a `t` holding the
    // animation clock, and -Wshadow flagged the collision.
    const float openFrac = d.angle / 90.0f;
    const float w = d.width * (1.0f - openFrac) + 3.0f;
    Rectangle r = {d.pos.x - w * 0.5f, d.pos.y - d.height, w, d.height};
    DrawRectangleRec(r, d.BlocksNow() ? Color{110, 90, 60, 255}
                                      : Color{80, 70, 55, 255});
    DrawRectangleLinesEx(r, 1.0f, GRAY);
    if (Vector2Distance(playerPos, d.pos) < 70.0f)
      DrawText("[F] DOOR", (int)d.pos.x - 30, (int)d.pos.y - d.height - 18, 12,
               YELLOW);
  }

  for (const auto &io : interactives) {
    if (!visible(io.pos.x))
      continue;
    atlas.DrawFrameFit(io.sprite, io.pos, 30.0f, false,
                       io.isActive ? GRAY : WHITE);
    if (!io.isActive && Vector2Distance(playerPos, io.pos) < 70.0f)
      DrawText("[F] ALARM", (int)io.pos.x - 32, (int)io.pos.y - 34, 12, ORANGE);
  }

  for (const auto &box : lootBoxes) {
    if (!visible(box.pos.x))
      continue;
    atlas.DrawFrame(box.spriteId, box.pos, 0.85f, false,
                    box.isOpened ? GRAY : WHITE);
    if (Vector2Distance(playerPos, box.pos) < Constants::LOOT_INTERACT_RADIUS) {
      DrawText("[F] SEARCH LOOT BOX", (int)box.pos.x - 60, (int)box.pos.y - 35,
               12, YELLOW);
    }
  }

  for (const auto &c : corpses) {
    if (!visible(c.pos.x))
      continue;

    atlas.DrawFrame(c.sprite, c.pos, c.scale, c.flipX, Fade(GRAY, 0.85f));
    if (!c.looted && !c.loot.empty() &&
        Vector2Distance(playerPos, c.pos) < Constants::LOOT_INTERACT_RADIUS) {
      DrawText("[F] SEARCH BODY", (int)c.pos.x - 55, (int)c.pos.y - 35, 12,
               YELLOW);
    }
  }

  for (const auto &e : enemies) {
    if (!e.alive || !visible(e.pos.x))
      continue;
    bool flipX = (e.facingLerp < 0.5f);
    EnemySpriteSpec spec = GetEnemySpriteSpec(e);
    float drawScale = (e.rank == EnemyRank::Boss) ? 1.1f : 0.95f;
    if (spec.botFrame != nullptr) {
      atlas.DrawComposite(spec.frame, spec.botFrame, e.pos, drawScale, flipX);
    } else {
      atlas.DrawFrame(spec.frame, e.pos, drawScale, flipX);
    }

    float halfHeight;
    if (spec.botFrame != nullptr) {
      Rectangle topRect = atlas.GetFrame(spec.frame);
      Rectangle botRect = atlas.GetFrame(spec.botFrame);
      halfHeight = (topRect.height + botRect.height) * drawScale * 0.5f;
    } else {
      Rectangle frameRect = atlas.GetFrame(spec.frame);
      halfHeight = frameRect.height * drawScale * 0.5f;
    }
    float headTopY = e.pos.y - halfHeight;

    if (e.rank == EnemyRank::Boss)

      DrawTextL(ActiveMap().bossLoc[(int)g_lang], (int)e.pos.x - 30,
                (int)headTopY - 18, 12, RED);

    if (e.state == EnemyState::Alert) {
      DrawText("!", (int)e.pos.x - 3, (int)headTopY - 10, 20, YELLOW);
    } else if (e.isHealing) {
      DrawText("+", (int)e.pos.x - 4, (int)headTopY - 14, 22, GREEN);
    } else if (e.isFlanking) {
      DrawText("->", (int)e.pos.x - 8, (int)headTopY - 12, 16, ORANGE);
    } else if (e.detectionMeter >= 0.6f) {

      DrawText("?", (int)e.pos.x - 3, (int)headTopY - 10, 20, YELLOW);
    }

    if (e.detectionMeter > 0.05f && e.state == EnemyState::Patrol) {
      DrawRectangle((int)e.pos.x - 12, (int)headTopY - 22, 24, 3,
                    Fade(BLACK, 0.6f));
      DrawRectangle((int)e.pos.x - 12, (int)headTopY - 22,
                    (int)(24.0f * e.detectionMeter), 3, YELLOW);
    }

    Color factionCol = FactionColor(e.faction);
    float barY = headTopY - 8.0f;
    DrawRectangle((int)e.pos.x - 15, (int)barY, 30, 4, Fade(BLACK, 0.6f));
    DrawRectangle((int)e.pos.x - 15, (int)barY,
                  (int)(30.0f * (e.health / e.maxHealth)), 4, factionCol);
  }

  for (const auto &g : grenades)
    if (visible(g.pos.x))
      atlas.DrawFrameFit("sprite_55", g.pos, 18.0f);

  for (const auto &b : bullets) {
    if (!visible(b.pos.x))
      continue;
    DrawCircle((int)b.pos.x, (int)b.pos.y, 3, b.isEnemy ? RED : YELLOW);
  }
  for (const auto &ef : effects) {
    if (!visible(ef.pos.x))
      continue;
    atlas.DrawFrame(ef.frames[ef.currentFrameIdx], ef.pos, ef.scale);
  }

  Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), camera);
  bool flipP = (mouseWorld.x < playerPos.x);
  const char *playerSprite;
  if (!isGrounded) {
    playerSprite = "sprite_160";
  } else if (playerIsMoving) {
    static const char *walkFrames[4] = {"sprite_156", "sprite_157",
                                        "sprite_158", "sprite_159"};
    playerSprite = walkFrames[playerWalkFrame];
  } else {
    playerSprite = "sprite_164";
  }
  atlas.DrawFrame(playerSprite, playerPos, 1.0f, flipP);

  for (const auto &ex : extraExits) {
    bool usable = (ex.type == ExtractType::Paid)     ? (money >= ex.cost)
                  : (ex.type == ExtractType::Beacon) ? ex.unlocked
                                                     : true;
    Color ring = usable ? GREEN : RED;
    DrawCircleLines((int)ex.pos.x, (int)ex.pos.y, ex.radius, ring);
    const char *label =
        (ex.type == ExtractType::Paid)
            ? TextFormat("%s  [$%d]", ex.name.c_str(), ex.cost)
            : (ex.unlocked ? TextFormat("%s  [READY]", ex.name.c_str())
                           : TextFormat("%s  [NEEDS BEACON]", ex.name.c_str()));
    DrawText(label, (int)ex.pos.x - 70, (int)ex.pos.y - (int)ex.radius - 18, 13,
             ring);
    if (ex.extracting) {
      DrawRectangle((int)ex.pos.x - 50, (int)ex.pos.y + 30, 100, 6,
                    Fade(BLACK, 0.6f));
      DrawRectangle((int)ex.pos.x - 50, (int)ex.pos.y + 30,
                    (int)(100.0f * (ex.timer / Constants::EXTRACT_TIME)), 6,
                    GREEN);
    }
  }

  DrawCircleLines((int)extractPoint.pos.x, (int)extractPoint.pos.y,
                  extractPoint.radius, GREEN);
  DrawText(extractPoint.name.c_str(), (int)extractPoint.pos.x - 80,
           (int)extractPoint.pos.y - 10, 12, GREEN);

  EndMode2D();

  if (medical.painTimer > 0.0f) {
    float alpha =
        std::min(1.0f, medical.painTimer / Constants::PAIN_FLASH_DURATION) *
        0.35f;
    DrawRectangleLinesEx(
        {0, 0, (float)Constants::SCREEN_WIDTH, (float)Constants::SCREEN_HEIGHT},
        18, Fade(RED, alpha));
  }

  for (const auto &sm : smokes) {
    float a = std::min(1.0f, sm.life / 1.0f);
    DrawCircle((int)sm.pos.x, (int)sm.pos.y, sm.radius,
               Fade(LIGHTGRAY, 0.45f * a));
    DrawCircleLines((int)sm.pos.x, (int)sm.pos.y, sm.radius,
                    Fade(GRAY, 0.6f * a));
  }

  if (reinforceMarkerTimer > 0.0f) {
    float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 5.0f);
    DrawCircleLines((int)reinforceMarker.x, (int)reinforceMarker.y,
                    70.0f + pulse * 12.0f, Fade(RED, 0.8f));
    DrawText("REINFORCEMENTS", (int)reinforceMarker.x - 60,
             (int)reinforceMarker.y - 96, 14, RED);
  }

  if (pingTimer > 0.0f) {
    float blink = (sinf((float)GetTime() * 6.0f) * 0.5f + 0.5f);
    Color c = Fade(SKYBLUE, 0.35f + 0.55f * blink);
    DrawTriangle({pingPosition.x, pingPosition.y - 26.0f},
                 {pingPosition.x - 10.0f, pingPosition.y - 44.0f},
                 {pingPosition.x + 10.0f, pingPosition.y - 44.0f}, c);
  }

  {
    Vector2 m = GetScreenToWorld2D(GetMousePosition(), camera);
    const ItemDef &wd =
        ItemDatabase::Get().GetDef(loadout.primaryWeapon.itemId);
    float spread = wd.spreadBase + spreadAccum;
    if (medical.energy <= 0.0f)
      spread *= 1.6f;
    float gap = 5.0f + spread * 2.6f;
    float len = 7.0f;
    Color cc = Fade(WHITE, 0.85f);
    DrawRectangle((int)(m.x - gap - len), (int)m.y - 1, (int)len, 2, cc);
    DrawRectangle((int)(m.x + gap), (int)m.y - 1, (int)len, 2, cc);
    DrawRectangle((int)m.x - 1, (int)(m.y - gap - len), 2, (int)len, cc);
    DrawRectangle((int)m.x - 1, (int)(m.y + gap), 2, (int)len, cc);
  }

  DrawHUD(atlas);
}

void Game2DEngine::DrawDirectionIndicators() {

  Vector2 anchor = GetWorldToScreen2D(playerPos, camera);
  float cxp = anchor.x, cyp = anchor.y;
  float ringR = std::min(cxp, cyp) * 0.72f;

  if (gunshotTimer > 0.0f) {
    Vector2 d = lastGunshotPos - playerPos;
    float len = Vector2Length(d);
    if (len > 1.0f) {
      Vector2 n = {d.x / len, d.y / len};
      float alpha = std::min(1.0f, gunshotTimer / 2.0f) * 0.7f;
      float dist = std::min(1.0f, len / 1200.0f);
      float size = 16.0f * (1.3f - dist * 0.6f);
      Vector2 at = {cxp + n.x * ringR, cyp + n.y * ringR};
      Vector2 perp = {-n.y, n.x};
      DrawTriangle({at.x + n.x * size, at.y + n.y * size},
                   {at.x - perp.x * size * 0.6f, at.y - perp.y * size * 0.6f},
                   {at.x + perp.x * size * 0.6f, at.y + perp.y * size * 0.6f},
                   Fade(YELLOW, alpha));
    }
  }

  if (damageDirTimer > 0.0f) {
    Vector2 d = lastAttackerPos - playerPos;
    float len = Vector2Length(d);
    if (len > 1.0f) {
      float ang = atan2f(d.y, d.x) * RAD2DEG;
      float alpha = std::min(1.0f, damageDirTimer / 1.5f) * 0.55f;
      DrawRing({cxp, cyp}, ringR, ringR + 16.0f, ang - 15.0f, ang + 15.0f, 24,
               Fade(RED, alpha));
    }
  }
}

void Game2DEngine::DrawCompass() {
  int w = Constants::SCREEN_WIDTH;
  int cx = w / 2, top = 58;
  int barW = 320, barH = 16;
  DrawRectangle(cx - barW / 2, top, barW, barH, Fade(BLACK, 0.45f));
  DrawRectangleLines(cx - barW / 2, top, barW, barH, Fade(GRAY, 0.5f));

  float facing = (playerFacingLerp >= 0.5f) ? 1.0f : -1.0f;
  int px = cx + (int)(facing * 26.0f);
  DrawTriangle({(float)px, (float)top + 3.0f},
               {(float)px - 6.0f, (float)top + 13.0f},
               {(float)px + 6.0f, (float)top + 13.0f}, Fade(WHITE, 0.75f));

  auto pin = [&](float wx, Color c) {
    float rel = std::clamp((wx - playerPos.x) / 1600.0f, -1.0f, 1.0f);
    int ix = cx + (int)(rel * (barW * 0.5f - 8.0f));
    DrawRectangle(ix - 1, top + 2, 3, barH - 4, Fade(c, 0.85f));
  };
  pin(extractPoint.pos.x, GREEN);
  for (const auto &ex : extraExits) {
    bool usable =
        (ex.type == ExtractType::Paid) ? (money >= ex.cost) : ex.unlocked;
    pin(ex.pos.x, usable ? SKYBLUE : Fade(GRAY, 0.6f));
  }
}

void Game2DEngine::DrawHUD(const SpriteAtlas &atlas) {

  if (flashScreenTimer > 0.0f) {
    flashScreenTimer -= GetFrameTime();
    float a = std::min(1.0f, flashScreenTimer / 0.9f);
    DrawRectangle(0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT,
                  Fade(WHITE, 0.85f * a));
  }

  if (extractFadeTimer > 0.0f) {
    extractFadeTimer -= GetFrameTime();
    float a = 1.0f - std::max(0.0f, extractFadeTimer / 0.5f);
    DrawRectangle(0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT,
                  Fade(WHITE, a));
  }
  DrawCompass();

  {
    const ZoneDef &zd = ActiveMap().zones[currentZone];
    float h = zoneHeat[currentZone];
    Color hc = (h > 3.0f) ? RED : (h > 1.5f) ? ORANGE : Fade(WHITE, 0.7f);
    DrawText(zd.name, 15, 58, 13, Fade(hc, 0.75f));

    DrawRectangle(15, 74, 90, 4, Fade(BLACK, 0.5f));
    DrawRectangle(15, 74, (int)(90.0f * std::min(1.0f, h / 6.0f)), 4,
                  Fade(hc, 0.8f));
  }

  DrawRectangle(0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT,
                Fade(zoneTintCurrent, 0.16f));

  if (zoneBannerTimer > 0.0f) {
    float a = std::min(1.0f, zoneBannerTimer / 0.6f);
    int tw = MeasureText(zoneBannerName, 24);
    DrawRectangle(Constants::SCREEN_WIDTH / 2 - tw / 2 - 20, 150, tw + 40, 40,
                  Fade(BLACK, 0.7f * a));
    DrawText(zoneBannerName, Constants::SCREEN_WIDTH / 2 - tw / 2, 158, 24,
             Fade(GOLD, a));
  }
  DrawDirectionIndicators();

  if (!missions.empty()) {
    int my = 62;
    DrawTextL(T(L_CONTRACTS), Constants::SCREEN_WIDTH - 250, my, 13, GOLD);
    my += 18;
    for (const auto &ms : missions) {
      int cur = ms.progress;
      if (ms.type == Mission::Type::CollectValue)
        cur = raidLootValue;
      if (ms.type == Mission::Type::ExtractNoDeathKills)
        cur = usedMedkitThisRaid ? 0 : 1;
      bool ok = (cur >= ms.target);

      const char *fmt = (ms.type == Mission::Type::KillAny) ? T(L_M_KILL)
                        : (ms.type == Mission::Type::CollectValue)
                            ? T(L_M_LOOT)
                            : T(L_M_NOMED);
      const char *desc = (ms.type == Mission::Type::ExtractNoDeathKills)
                             ? fmt
                             : TextFormat(fmt, ms.target);
      DrawTextL(TextFormat("%s %s (%d/%d)", ok ? "[v]" : "[ ]", desc,
                           std::min(cur, ms.target), ms.target),
                Constants::SCREEN_WIDTH - 250, my, 11, ok ? GREEN : LIGHTGRAY);
      my += 15;
    }
  }

  if (achievePopupTimer > 0.0f) {
    achievePopupTimer -= GetFrameTime();
    float a = std::min(1.0f, achievePopupTimer / 1.0f);
    int tw = MeasureText(achievePopup.c_str(), 20);
    DrawText(achievePopup.c_str(), Constants::SCREEN_WIDTH / 2 - tw / 2, 200,
             20, Fade(GOLD, a));
  }

  if (friendlyFireMsg > 0.0f) {
    const char *msg = playerBetrayed ? "BETRAYED - your faction is now hostile!"
                                     : "Friendly Fire";
    Color c = playerBetrayed ? RED : GRAY;
    int tw = MeasureText(msg, 20);
    DrawText(msg, Constants::SCREEN_WIDTH / 2 - tw / 2, 120, 20, c);
  }

  DrawText(TextFormat("FACTION: %s%s", FactionName(playerFaction),
                      playerBetrayed ? "  [BETRAYER]" : ""),
           Constants::SCREEN_WIDTH - 250, 40, 13,
           playerBetrayed ? RED : FactionColor(playerFaction));

  DrawRectangle(0, 0, Constants::SCREEN_WIDTH, 55,
                Fade(BLACK, 0.85f * hudAlpha));
  DrawText(TextFormat("TIME LEFT: %02d:%02d", (int)raidTimeLeft / 60,
                      (int)raidTimeLeft % 60),
           20, 15, 18, WHITE);

  atlas.DrawFrame(
      ItemDatabase::Get().GetDef(loadout.primaryWeapon.itemId).spriteId,
      {200.0f, 27.0f}, 0.55f);

  DrawText(TextFormat(
               "AMMO: %d/%d  [+%d]", loadout.primaryWeapon.currentAmmo,
               ItemDatabase::Get().GetDef(loadout.primaryWeapon.itemId).maxAmmo,
               BackpackCount(loadedAmmoType)),
           225, 15, 18, YELLOW);

  DrawText(TextFormat("%s(%d)", useApAmmo ? "AP" : "FMJ",
                      BackpackCount(useApAmmo ? "ammo_545_ap" : "ammo_545")),
           455, 17, 14, useApAmmo ? ORANGE : LIGHTGRAY);
  DrawText(TextFormat("LOOT VALUE: $%d", raidLootValue), 520, 15, 18, GOLD);
  DrawText(TextFormat("MODE: %s", mode == GameMode::TacticalOps
                                      ? "TACTICAL PMC"
                                      : "COVERT SCAV"),
           760, 15, 18, mode == GameMode::TacticalOps ? RED : GREEN);

  DrawTextL(TextFormat("%s: %s (%s %d)%s", T(L_SELECT_ZONE),
                       ActiveMap().nameLoc[(int)g_lang], T(L_TIER),
                       ActiveMap().tier, mapMirrored ? "  [MIRRORED]" : ""),
            520, 40, 13, ActiveMap().accent);

  int hudX = 15, hudY = 70;
  DrawRectangle(hudX, hudY, 200, 260, Fade(BLACK, 0.8f));
  DrawText("[BODY LIMB HEALTH]", hudX + 10, hudY + 10, 14, SKYBLUE);
  int lineY = hudY + 32;
  for (const auto &limb : medical.limbs) {
    Color c = GREEN;
    if (limb.hp < limb.maxHp * 0.5f)
      c = YELLOW;
    if (limb.hp <= 0.0f)
      c = RED;
    DrawText(
        TextFormat("%-7s: %.0f/%.0f", limb.name.c_str(), limb.hp, limb.maxHp),
        hudX + 10, lineY, 12, c);
    if (limb.isBleeding)

      atlas.DrawFrameFit("sprite_316", {(float)hudX + 148, (float)lineY + 5},
                         14.0f);
    if (limb.isFractured)
      atlas.DrawFrameFit("sprite_302", {(float)hudX + 172, (float)lineY + 5},
                         14.0f);
    lineY += 22;
  }

  lineY += 4;
  Color hydColor =
      medical.hydration <= Constants::LOW_STAT_THRESHOLD ? RED : SKYBLUE;
  Color enColor =
      medical.energy <= Constants::LOW_STAT_THRESHOLD ? RED : SKYBLUE;
  DrawText(TextFormat("HYDRATION: %.0f/100", medical.hydration), hudX + 10,
           lineY, 12, hydColor);
  lineY += 20;
  DrawText(TextFormat("ENERGY   : %.0f/100", medical.energy), hudX + 10, lineY,
           12, enColor);
  lineY += 20;

  if (medical.painkillerTimer > 0.0f) {
    DrawText(TextFormat("PAINKILLER: %.0fs", medical.painkillerTimer),
             hudX + 10, lineY, 12, ORANGE);
  }

  DrawRectangle(0, Constants::SCREEN_HEIGHT - 35, Constants::SCREEN_WIDTH, 35,
                Fade(BLACK, 0.9f));
  DrawText("A/D: MOVE | SPACE: JUMP | LMB: SHOOT | R: RELOAD | G: GRENADE | 1: "
           "BANDAGE 2: MEDKIT 3: SPLINT 4: PAINKILLER 5: RATION 6: WATER | "
           "G/H/J: FRAG/FLASH/SMOKE | Z: AMMO | TAB: INV | U: UNSTUCK",
           15, Constants::SCREEN_HEIGHT - 25, 12, WHITE);

  if (isTutorial && !isDead && !isVictory) {
    static const char *steps[] = {
        "TRAINING: Use A / D to move, SPACE to jump.",
        "TRAINING: Aim with the mouse, hold LMB to fire. R reloads.",
        "TRAINING: Press G to throw a grenade. Mind the blast radius.",
        "TRAINING: Walk to a crate or a body and press F to loot it.",
        "TRAINING: Wounded limbs bleed - press 1 for a bandage.",
        "TRAINING: Reach the green EXTRACTION ZONE on the right to finish.",
    };
    constexpr int stepCount = 6;
    int idx = std::min(tutorialStep, stepCount - 1);
    int boxW = 720, boxH = 62;
    int bx = Constants::SCREEN_WIDTH / 2 - boxW / 2, by = 76;
    DrawRectangle(bx, by, boxW, boxH, Fade(BLACK, 0.85f));
    DrawRectangleLines(bx, by, boxW, boxH, GOLD);
    DrawText(steps[idx], bx + 16, by + 12, 15, GOLD);
    DrawText(
        TextFormat("Step %d / %d      [ESC] SKIP TUTORIAL", idx + 1, stepCount),
        bx + 16, by + 36, 13, LIGHTGRAY);
  }

  if (castTimer > 0.0f) {
    int cx = Constants::SCREEN_WIDTH / 2 - 120;
    int cy = Constants::SCREEN_HEIGHT - 110;
    DrawRectangle(cx, cy, 240, 30, DARKGRAY);
    float progress = 1.0f - (castTimer / castMaxTime);
    DrawRectangle(cx, cy, (int)(240.0f * progress), 30, GREEN);
    DrawText("USING MEDICAL ITEM...", cx + 45, cy + 8, 14, WHITE);
  }

  if (extractPoint.extracting) {
    DrawText(TextFormat("EXTRACTING... %.1f S",
                        Constants::EXTRACT_TIME - extractPoint.timer),
             Constants::SCREEN_WIDTH / 2 - 100, 120, 24, GREEN);
  }

  if (showInventory) {
    DrawRectangle(220, 90, 580, 500, Fade(BLACK, 0.92f));
    DrawRectangleLines(220, 90, 580, 500, GOLD);
    DrawText("[BACKPACK INVENTORY]", 240, 110, 20, GOLD);
    int iy = 150;
    for (const auto &item : loadout.backpack) {
      const ItemDef &def = ItemDatabase::Get().GetDef(item.itemId);
      DrawText(TextFormat("- %-22s  x%d  (Value: $%d)", def.name.c_str(),
                          item.count, def.value * item.count),
               240, iy, 16, WHITE);
      iy += 30;
    }
  }

  if (isDead) {
    DrawRectangle(0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT,
                  Fade(RED, 0.7f));
    if (endReason == RaidEndReason::Abandoned) {
      DrawText("RAID ABANDONED", Constants::SCREEN_WIDTH / 2 - 145, 250, 32,
               WHITE);
      DrawText("You pulled out mid-operation. Counted as a loss.",
               Constants::SCREEN_WIDTH / 2 - 220, 300, 18, YELLOW);
    } else if (endReason == RaidEndReason::TimedOut) {
      DrawText("RAID TIMED OUT", Constants::SCREEN_WIDTH / 2 - 140, 250, 32,
               WHITE);
      DrawText("You failed to extract before time ran out.",
               Constants::SCREEN_WIDTH / 2 - 210, 300, 18, YELLOW);
    } else {
      DrawText("KILLED IN ACTION (KIA)", Constants::SCREEN_WIDTH / 2 - 180, 250,
               32, WHITE);
    }

    DrawText(
        isTutorial
            ? "Training raid - nothing was lost. Covert Ops is now unlocked."
            : "Your equipped gear and this raid's loot are lost.",
        Constants::SCREEN_WIDTH / 2 - 200, 300 + 26, 16, Fade(WHITE, 0.75f));
    DrawText("[ENTER] / [M] / click  -  RETURN TO LOBBY",
             Constants::SCREEN_WIDTH / 2 - 200, 320 + 20, 20, YELLOW);
    DrawText("Re-equip in your Stash, then deploy again.",
             Constants::SCREEN_WIDTH / 2 - 175, 346 + 24, 15, LIGHTGRAY);
  } else if (isVictory) {
    DrawRectangle(0, 0, Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT,
                  Fade(DARKGREEN, 0.8f));
    DrawText("EXTRACTION SUCCESSFUL!", Constants::SCREEN_WIDTH / 2 - 200, 220,
             32, GOLD);
    DrawText(TextFormat("TOTAL LOOT SECURED: $%d", raidLootValue + 10000),
             Constants::SCREEN_WIDTH / 2 - 140, 280, 20, WHITE);
    DrawText("Gear and loot have been moved to your Stash.",
             Constants::SCREEN_WIDTH / 2 - 190, 306, 16, Fade(WHITE, 0.75f));

    DrawText(
        TextFormat("Best find : %s ($%d)",
                   raidBestItemName.empty() ? "-" : raidBestItemName.c_str(),
                   raidBestItemValue),
        Constants::SCREEN_WIDTH / 2 - 190, 332, 15, GOLD);
    DrawText(TextFormat("Longest kill : %.0f m", raidFarthestKill / 32.0f),
             Constants::SCREEN_WIDTH / 2 - 190, 352, 15, GOLD);
    DrawText("[ENTER] / [M] / click  -  RETURN TO LOBBY",
             Constants::SCREEN_WIDTH / 2 - 200, 386, 20, YELLOW);
    DrawText("Your loot is banked. Re-equip and deploy again.",
             Constants::SCREEN_WIDTH / 2 - 190, 412, 15, LIGHTGRAY);
  }
}
