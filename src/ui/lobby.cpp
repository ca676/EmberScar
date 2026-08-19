// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Lobby rendering and interaction.

#include "ui/lobby.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#include "audio/audio.h"
#include "core/constants.h"
#include "i18n/localization.h"
#include "input/input.h"
#include "platform/screen.h"

std::optional<GameMode> DrawDeployTab(Game2DEngine &game, int &selMap,
                                      int &deployStage, GameMode &pendingMode,
                                      bool &startTutorial) {
  const int cx = Constants::SCREEN_WIDTH / 2;
  Vector2 mouse = GetMousePosition();
  std::optional<GameMode> chosen = std::nullopt;

  if (deployStage == 0) {

    DrawTextL(T(L_SELECT_MODE), 60, 144, 16, SKYBLUE);
    ModeCard cards[2] = {
        {{(float)cx - 320.0f, 180.0f, 280.0f, 300.0f},
         GameMode::TacticalOps,
         L_TACTICAL,
         L_TACTICAL_1,
         L_TACTICAL_2,
         L_TACTICAL_3,
         "[1]",
         RED},
        {{(float)cx + 40.0f, 180.0f, 280.0f, 300.0f},
         GameMode::CovertOps,
         L_COVERT,
         L_COVERT_1,
         L_COVERT_2,
         L_COVERT_3,
         "[2]",
         GREEN},
    };
    for (const auto &card : cards) {
      bool isCovert = (card.mode == GameMode::CovertOps);
      bool locked = isCovert && !game.tutorialDone;
      bool leadsToTutorial = !isCovert && !game.tutorialDone;
      bool hover = CheckCollisionPointRec(mouse, card.rect);

      DrawRectangleRec(card.rect, locked ? Fade(BLACK, 0.65f)
                                         : (hover ? Fade(card.accent, 0.22f)
                                                  : Fade(DARKGRAY, 0.45f)));
      DrawRectangleLinesEx(card.rect, (hover && !locked) ? 3.0f : 2.0f,
                           locked ? GRAY : card.accent);
      DrawTextL(T(card.title), (int)card.rect.x + 20, (int)card.rect.y + 16, 22,
                locked ? GRAY : card.accent);
      DrawTextL(T(card.line1), (int)card.rect.x + 20, (int)card.rect.y + 62, 15,
                locked ? GRAY : WHITE);
      DrawTextL(T(card.line2), (int)card.rect.x + 20, (int)card.rect.y + 88, 13,
                locked ? GRAY : LIGHTGRAY);
      DrawTextL(T(card.line3), (int)card.rect.x + 20, (int)card.rect.y + 112,
                13, locked ? GRAY : LIGHTGRAY);

      if (locked) {

        DrawTextL(T(L_LOCKED), (int)card.rect.x + 20, (int)card.rect.y + 156,
                  16, RED);
        DrawTextL(T(L_NEED_TUTORIAL), (int)card.rect.x + 20,
                  (int)card.rect.y + 180, 11, RED);
      } else if (leadsToTutorial) {

        DrawTextL(T(L_TUTORIAL_TAG), (int)card.rect.x + 20,
                  (int)card.rect.y + 160, 11, GOLD);
      }

      DrawTextL(card.keyHint, (int)card.rect.x + 20,
                (int)(card.rect.y + card.rect.height) - 34, 20,
                locked ? GRAY : YELLOW);

      if (!locked && hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (leadsToTutorial) {
          startTutorial = true;
        } else {
          pendingMode = card.mode;
          deployStage = 1;
        }
      }
    }
    if (IsKeyPressed(KEY_ONE)) {
      if (!game.tutorialDone) {
        startTutorial = true;
      } else {
        pendingMode = GameMode::TacticalOps;
        deployStage = 1;
      }
    }
    if (IsKeyPressed(KEY_TWO) && game.tutorialDone) {
      pendingMode = GameMode::CovertOps;
      deployStage = 1;
    }
    DrawTextL(T(L_BACK_HINT), cx - MeasureTextL(T(L_BACK_HINT), 15) / 2, 505,
              15, GRAY);

    // 教學戰局的重玩入口已移除（依玩家要求）：教學只在首次遊玩時進行一次，
    // 之後不再提供重玩。首次那一局仍由上方 leadsToTutorial / KEY_ONE 觸發。
    return chosen;
  }

  DrawTextL(T(L_SELECT_ZONE), 60, 144, 16, SKYBLUE);
  float mapCardW = 300.0f, mapCardH = 130.0f;
  for (int i = 0; i < GAME_MAP_COUNT; ++i) {
    const MapDef &m = GAME_MAPS[i];
    Rectangle r = {60.0f + i * (mapCardW + 14.0f), 175.0f, mapCardW, mapCardH};

    bool locked = (i > 0) && (game.raidsCompleted < 3 || game.xp < m.unlockXp);
    bool active = (i == selMap);
    bool hover = CheckCollisionPointRec(mouse, r);

    DrawRectangleRec(r, locked ? Fade(BLACK, 0.65f)
                               : (active ? Fade(m.accent, 0.22f)
                                         : (hover ? Fade(GRAY, 0.25f)
                                                  : Fade(DARKGRAY, 0.35f))));
    DrawRectangleLinesEx(r, active ? 3.0f : 1.0f, locked ? GRAY : m.accent);
    DrawTextL(m.nameLoc[(int)g_lang], (int)r.x + 12, (int)r.y + 10, 17,
              locked ? GRAY : m.accent);
    DrawTextL(TextFormat("%s %d   %s %d-%d", T(L_TIER), m.tier, T(L_HOSTILES),
                         m.enemyMin, m.enemyMax),
              (int)r.x + 12, (int)r.y + 36, 12, locked ? GRAY : LIGHTGRAY);
    DrawTextL(TextFormat("%s: %s", T(L_BOSS), m.bossLoc[(int)g_lang]),
              (int)r.x + 12, (int)r.y + 56, 12, locked ? GRAY : LIGHTGRAY);
    if (locked) {
      DrawTextL(T(L_LOCKED), (int)r.x + 12, (int)r.y + 80, 14, RED);
      DrawTextL(TextFormat("%s %d/3   XP %d/%d", T(L_UNLOCK_PROG),
                           game.raidsCompleted, game.xp, m.unlockXp),
                (int)r.x + 12, (int)r.y + 100, 11, RED);
    } else {
      DrawTextL(m.subLoc[(int)g_lang], (int)r.x + 12, (int)r.y + 80, 10, GRAY);
      DrawTextL(TextFormat("%.0f %s", m.raidSeconds / 60.0f, T(L_MIN_RAID)),
                (int)r.x + 12, (int)r.y + 102, 12, YELLOW);
    }
    if (hover && !locked && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
      selMap = i;
  }

  if (selMap > 0 &&
      (game.raidsCompleted < 3 || game.xp < GAME_MAPS[selMap].unlockXp))
    selMap = 0;

  Rectangle goBtn = {(float)cx - 150.0f, 360.0f, 300.0f, 52.0f};
  bool goHover = CheckCollisionPointRec(mouse, goBtn);
  DrawRectangleRec(goBtn, goHover ? Fade(GREEN, 0.35f) : Fade(DARKGRAY, 0.5f));
  DrawRectangleLinesEx(goBtn, 2.0f, GREEN);
  const char *goLabel = TextFormat("%s  >>", T(L_DEPLOY));
  DrawTextL(goLabel, cx - MeasureTextL(goLabel, 22) / 2, 375, 22, GREEN);
  if ((goHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
      IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER))
    chosen = pendingMode;

  Rectangle backBtn = {(float)cx - 150.0f, 424.0f, 300.0f, 38.0f};
  bool backHover = CheckCollisionPointRec(mouse, backBtn);
  DrawRectangleRec(backBtn,
                   backHover ? Fade(GRAY, 0.35f) : Fade(DARKGRAY, 0.4f));
  DrawRectangleLinesEx(backBtn, 1.0f, GRAY);
  DrawTextL("< BACK  [B]", cx - MeasureTextL("< BACK  [B]", 16) / 2, 435, 16,
            LIGHTGRAY);
  if ((backHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) ||
      IsKeyPressed(KEY_B))
    deployStage = 0;

  return chosen;
}

void DrawStashTab(Game2DEngine &game, GameMode previewMode) {
  int y = 150;
  Vector2 mouse = GetMousePosition();
  DrawTextL(T(L_EQUIPPED), 60, y, 18, SKYBLUE);
  y += 28;

  auto showEquip = [&](LocKey label, const std::string &id) {
    if (id.empty()) {
      DrawTextL(TextFormat("%s: %s", T(label), T(L_NONE)), 80, y, 15, WHITE);
    } else if (game.StashCount(id) > 0) {
      DrawTextL(TextFormat("%s: %s", T(label),
                           ItemDatabase::Get().GetDef(id).name.c_str()),
                80, y, 15, WHITE);
    } else {
      DrawTextL(TextFormat("%s: %s  - OUT OF STOCK", T(label),
                           ItemDatabase::Get().GetDef(id).name.c_str()),
                80, y, 15, RED);
    }
    y += 22;
  };
  showEquip(L_WEAPON, game.equippedWeapon);

  if (previewMode == GameMode::CovertOps) {
    DrawTextL(TextFormat("%s: --  (not carried in Covert Ops)", T(L_ARMOR)), 80,
              y, 15, ORANGE);
    y += 22;
    DrawTextL(TextFormat("%s: --  (not carried in Covert Ops)", T(L_HELMET)),
              80, y, 15, ORANGE);
    y += 22;
  } else {
    showEquip(L_ARMOR, game.equippedArmor);
    showEquip(L_HELMET, game.equippedHelmet);
  }
  if (game.StashCount(game.equippedWeapon) <= 0)
    DrawTextL("  -> will deploy with a basic pistol instead", 80, y, 12,
              ORANGE),
        y += 20;
  y += 18;

  DrawTextL("FACTION STANDING", 60, y, 16, SKYBLUE);
  y += 24;
  auto repLine = [&](const char *nm, int rep) {
    const char *lvl = (rep >= 40)   ? "HUNTED"
                      : (rep >= 20) ? "HOSTILE"
                      : (rep >= 8)  ? "WARY"
                                    : "NEUTRAL";
    Color c = (rep >= 40)   ? RED
              : (rep >= 20) ? ORANGE
              : (rep >= 8)  ? YELLOW
                            : GREEN;
    DrawTextL(TextFormat("%-6s : %-8s (%d kills)", nm, lvl, rep), 80, y, 14, c);
    y += 20;
  };
  repLine("PMC", game.reputationPMC);
  repLine("SCAV", game.reputationSCAV);
  DrawTextL("Higher standing = enemies start more alert next raid.", 80, y, 11,
            GRAY);
  y += 28;

  DrawTextL(T(L_STASH), 60, y, 18, SKYBLUE);
  y += 24;
  DrawTextL(T(L_STASH_HINT), 60, y, 13, GRAY);
  y += 24;

  if (game.stash.empty()) {
    DrawTextL(T(L_STASH_EMPTY), 80, y, 15, GRAY);
    return;
  }

  for (const auto &s : game.stash) {
    if (y > Constants::SCREEN_HEIGHT - 60)
      break;
    const ItemDef &def = ItemDatabase::Get().GetDef(s.itemId);
    bool equippable = (def.category == ItemCategory::Weapon ||
                       def.category == ItemCategory::Armor ||
                       def.category == ItemCategory::Helmet);
    Rectangle row = {74.0f, (float)y - 3.0f, 430.0f, 22.0f};
    bool hover = equippable && CheckCollisionPointRec(mouse, row);
    if (hover)
      DrawRectangleRec(row, Fade(GOLD, 0.15f));
    bool isEquipped =
        (s.itemId == game.equippedWeapon || s.itemId == game.equippedArmor ||
         s.itemId == game.equippedHelmet);
    DrawTextL(
        TextFormat("%s  x%d  ($%d)", def.name.c_str(), s.count, def.value), 80,
        y, 15, equippable ? WHITE : LIGHTGRAY);
    if (equippable) {
      DrawTextL(isEquipped ? "*" : T(L_EQUIP), 430, y, 13,
                isEquipped ? GREEN : YELLOW);
      if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (def.category == ItemCategory::Weapon)
          game.equippedWeapon = s.itemId;
        else if (def.category == ItemCategory::Armor)
          game.equippedArmor = s.itemId;
        else
          game.equippedHelmet = s.itemId;
      }
    }
    y += 24;
  }
}

void DrawMarketTab(Game2DEngine &game) {
  int y = 150;
  Vector2 mouse = GetMousePosition();
  DrawTextL(T(L_BUY_HINT), 60, y, 15, SKYBLUE);
  y += 24;

  struct ShopItem {
    const char *id;
    int qty;
  };

  static const ShopItem shop[] = {
      {"ak47", 1},       {"smg", 1},      {"shotgun", 1},
      {"pistol", 1},     {"armor_t3", 1}, {"helmet_t3", 1},
      {"ammo_545", 300}, {"grenade", 5},  {"medkit", 2},
      {"bandage", 5},    {"splint", 2},   {"painkiller", 2},
      {"ration", 3},     {"water", 3},    {"extraction_beacon", 1},
      {"m4", 1},         {"svd", 1},      {"ammo_545_ap", 120},
      {"flashbang", 3},  {"smoke", 3},
  };
  for (const auto &item : shop) {
    const ItemDef &def = ItemDatabase::Get().GetDef(item.id);

    int price = (int)(def.value * 1.15f) * item.qty;
    bool afford = game.money >= price;
    Rectangle row = {74.0f, (float)y - 3.0f, 460.0f, 22.0f};
    bool hover = CheckCollisionPointRec(mouse, row);
    if (hover && afford)
      DrawRectangleRec(row, Fade(GREEN, 0.15f));
    DrawTextL(TextFormat("%s x%d  -  $%d", def.name.c_str(), item.qty, price),
              80, y, 15, afford ? WHITE : Fade(GRAY, 0.6f));
    if (hover && afford && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      game.money -= price;
      game.AddToStash({item.id, item.qty, 0});

      game.marketMsg =
          std::string("+ ") + def.name + " x" + std::to_string(item.qty);
      game.marketMsgTimer = 2.0f;
    }
    y += 22;
  }

  y += 14;
  DrawTextL(T(L_SELL), 60, y, 16, SKYBLUE);
  y += 24;
  int sellTotal = 0, sellCount = 0;
  for (const auto &s : game.stash) {
    const ItemDef &def = ItemDatabase::Get().GetDef(s.itemId);
    if (def.category != ItemCategory::Valuable)
      continue;
    int linePrice = (int)(def.value * 0.8f) * s.count;
    sellTotal += linePrice;
    ++sellCount;
    DrawTextL(
        TextFormat("%s x%d  ->  $%d", def.name.c_str(), s.count, linePrice), 80,
        y, 14, LIGHTGRAY);
    y += 20;
  }
  y += 6;
  if (sellCount > 0) {
    Rectangle sellBtn = {74.0f, (float)y - 3.0f, 400.0f, 24.0f};
    bool hover = CheckCollisionPointRec(mouse, sellBtn);
    if (hover)
      DrawRectangleRec(sellBtn, Fade(GOLD, 0.18f));
    DrawTextL(TextFormat("[S] %s $%d", T(L_SELL_ALL), sellTotal), 80, y, 16,
              GOLD);
    if (IsKeyPressed(KEY_S) ||
        (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))) {
      game.money += sellTotal;
      game.stash.erase(
          std::remove_if(
              game.stash.begin(), game.stash.end(),
              [](const ItemStack &st) {
                return ItemDatabase::Get().GetDef(st.itemId).category ==
                       ItemCategory::Valuable;
              }),
          game.stash.end());
      game.marketMsg = std::string("+ $") + std::to_string(sellTotal);
      game.marketMsgTimer = 2.0f;
    }
  } else {
    DrawTextL(T(L_NO_VALUABLES), 80, y, 14, GRAY);
  }
}

void DrawStatsTab(Game2DEngine &game) {
  int y = 150;
  DrawTextL(T(L_OP_RECORD), 60, y, 18, SKYBLUE);
  y += 30;
  int total = game.raidsDeployed;
  float rate =
      (total > 0) ? (100.0f * game.statExtractions / (float)total) : 0.0f;

  const int labelX = 80, valueX = 260;
  auto statLine = [&](LocKey k, const char *value, Color c) {
    DrawTextL(T(k), labelX, y, 15, LIGHTGRAY);
    DrawTextL(value, valueX, y, 15, c);
    y += 22;
  };
  statLine(L_S_DEPLOYED, TextFormat("%d", total), WHITE);
  statLine(L_S_COMPLETED, TextFormat("%d", game.raidsCompleted), WHITE);
  statLine(L_S_EXFILS, TextFormat("%d", game.statExtractions), WHITE);
  statLine(L_S_RATE, TextFormat("%.0f%%", (double)rate),
           rate >= 50.0f ? GREEN : ORANGE);
  statLine(L_S_KILLS, TextFormat("%d", game.statTotalKills), WHITE);
  statLine(L_S_BEST, TextFormat("$%d", game.statBestLoot), GOLD);
  statLine(L_S_XP, TextFormat("%d", game.xp), WHITE);
  y += 12;

  DrawTextL(T(L_EXFIL_RATE), 80, y, 14, GRAY);
  y += 20;
  DrawRectangle(80, y, 300, 16, Fade(DARKGRAY, 0.6f));
  DrawRectangle(80, y, (int)(300.0f * rate / 100.0f), 16,
                rate >= 50.0f ? GREEN : ORANGE);
  DrawRectangleLines(80, y, 300, 16, GRAY);
  y += 40;

  DrawTextL(T(L_ACHIEVEMENTS), 60, y, 18, SKYBLUE);
  y += 26;
  static const LocKey achNames[4] = {L_ACH_FIRST, L_ACH_VETERAN, L_ACH_BIGSCORE,
                                     L_ACH_BOSS};
  for (int i = 0; i < 4; ++i) {
    bool got = (i < (int)game.achievements.size()) && game.achievements[i];
    DrawTextL(TextFormat("%s %s", got ? "[v]" : "[ ]", T(achNames[i])), 80, y,
              14, got ? GOLD : GRAY);
    y += 20;
  }
}

void DrawSettingsTab(Game2DEngine &game) {
  (void)game;
  Vector2 mouse = GetMousePosition();
  int top = 140;

  DrawTextL(T(L_KEYBINDS), 60, top, 18, GOLD);
  DrawTextL(T(L_REBIND_HINT), 60, top + 24, 12, GRAY);

  const int rows = (ACT_COUNT + 1) / 2;
  const int rowH = 26;
  const int colW = 460;
  const int listTop = top + 48;

  bool changed = false;
  for (int a = 0; a < ACT_COUNT; ++a) {
    int col = a / rows;
    int row = a % rows;
    int x = 60 + col * colW;
    int y = listTop + row * rowH;

    DrawTextL(ACTION_LOC[a][(int)g_lang], x, y + 4, 13, LIGHTGRAY);

    for (int slot = 0; slot < 2; ++slot) {
      Rectangle box = {(float)(x + 246 + slot * 96), (float)y, 88.0f, 20.0f};
      bool hover = CheckCollisionPointRec(mouse, box);
      bool waiting = (g_rebindSlot == a * 2 + slot);
      int code = (slot == 0) ? g_bind[a].primary : g_bind[a].alt;

      Color fill = waiting
                       ? Fade(GOLD, 0.35f)
                       : (hover ? Fade(GRAY, 0.35f) : Fade(DARKGRAY, 0.35f));
      DrawRectangleRec(box, fill);
      DrawRectangleLinesEx(box, 1.0f,
                           waiting ? GOLD : (hover ? LIGHTGRAY : GRAY));

      const char *label;
      if (waiting) {

        label = (std::fmod(GetTime(), 0.8) < 0.4) ? T(L_PRESS_KEY) : "";
      } else {
        label = BindName(code);
      }
      int lw = MeasureTextL(label, 12);
      DrawTextL(label, (int)(box.x + (box.width - lw) / 2.0f), (int)box.y + 4,
                12, waiting ? GOLD : (code == BIND_NONE ? DARKGRAY : RAYWHITE));

      if (hover && !RebindActive() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        BeginRebind(a * 2 + slot);
        Audio::PlayUi();
      }
    }
  }

  int audioY = listTop + rows * rowH + 20;
  DrawRectangle(60, audioY - 10, Constants::SCREEN_WIDTH - 120, 1,
                Fade(GRAY, 0.5f));
  DrawTextL(T(L_AUDIO), 60, audioY, 18, GOLD);

  Rectangle muteBtn = {60.0f, (float)audioY + 30.0f, 190.0f, 28.0f};
  bool muteHover = CheckCollisionPointRec(mouse, muteBtn);
  bool m = Audio::g_audio.muted;
  DrawRectangleRec(muteBtn,
                   m ? Fade(RED, 0.30f)
                     : (muteHover ? Fade(GRAY, 0.35f) : Fade(DARKGRAY, 0.35f)));
  DrawRectangleLinesEx(muteBtn, 1.0f, m ? RED : GRAY);
  DrawTextL(TextFormat("%s: %s  [%s]", T(L_MUTE), m ? "ON" : "OFF",
                       BindName(g_bind[ACT_MUTE].primary)),
            (int)muteBtn.x + 10, (int)muteBtn.y + 7, 14, m ? RED : LIGHTGRAY);
  if (muteHover && !RebindActive() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    Audio::g_audio.ToggleMute();
    changed = true;
  }

  Rectangle slider = {280.0f, (float)audioY + 36.0f, 300.0f, 14.0f};
  DrawRectangleRec(slider, Fade(DARKGRAY, 0.6f));
  DrawRectangleLinesEx(slider, 1.0f, GRAY);
  float vol = Audio::g_audio.masterVolume;
  DrawRectangleRec({slider.x, slider.y, slider.width * vol, slider.height},
                   Fade(GOLD, 0.45f));
  DrawTextL(TextFormat("%s  %d%%", T(L_MASTER_VOL), (int)(vol * 100 + 0.5f)),
            (int)slider.x, (int)slider.y - 20, 13, LIGHTGRAY);
  if (CheckCollisionPointRec(mouse, slider) && !RebindActive() &&
      IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
    float nv = (mouse.x - slider.x) / slider.width;
    nv = std::min(1.0f, std::max(0.0f, nv));
    if (std::fabs(nv - Audio::g_audio.masterVolume) > 0.005f) {
      Audio::g_audio.masterVolume = nv;
      changed = true;
    }
  }

  if (CheckCollisionPointRec(mouse, slider) &&
      IsMouseButtonReleased(MOUSE_BUTTON_LEFT))
    Audio::PlayUi();

  // 全螢幕按鈕已移除（依玩家要求）。切換方式仍在：上方按鍵設定裡的
  // 「全螢幕」那一列（預設 F11、可改可清除），以及寫死的 Alt+Enter。
  Rectangle resetBtn = {840.0f, (float)audioY + 30.0f, 140.0f, 28.0f};
  bool resetHover = CheckCollisionPointRec(mouse, resetBtn);
  DrawRectangleRec(resetBtn,
                   resetHover ? Fade(ORANGE, 0.3f) : Fade(DARKGRAY, 0.35f));
  DrawRectangleLinesEx(resetBtn, 1.0f, resetHover ? ORANGE : GRAY);
  DrawTextL(T(L_RESET_DEFAULTS), (int)resetBtn.x + 12, (int)resetBtn.y + 7, 14,
            resetHover ? ORANGE : LIGHTGRAY);
  if (resetHover && !RebindActive() &&
      IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
    ResetBindings();
    Audio::PlayUi();
    changed = true;
  }

  if (RebindActive()) {
    int w = Constants::SCREEN_WIDTH;
    DrawRectangle(w / 2 - 220, 300, 440, 84, Fade(BLACK, 0.88f));
    DrawRectangleLines(w / 2 - 220, 300, 440, 84, GOLD);
    const char *t1 = T(L_PRESS_KEY);
    DrawTextL(t1, w / 2 - MeasureTextL(t1, 22) / 2, 318, 22, GOLD);
    const char *t2 = T(L_REBIND_CANCEL);
    DrawTextL(t2, w / 2 - MeasureTextL(t2, 12) / 2, 352, 12, GRAY);
  }

  if (UpdateRebindCapture())
    changed = true;
  if (changed)
    SaveSettings();
}

std::optional<GameMode> DrawLobby(Game2DEngine &game, LobbyTab &tab,
                                  int &selMap, int &deployStage,
                                  GameMode &pendingMode, float dt,
                                  bool &startTutorial) {
  ClearBackground(BLACK);
  const int cx = Constants::SCREEN_WIDTH / 2;
  Vector2 mouse = GetMousePosition();

  // 遊戲名稱不在大廳顯示（依玩家要求，所有語系都不畫）。
  // 標題文字本身仍留在 LOC[L_TITLE]，視窗標題列還是 "Ember Scar"。
  DrawTextL(TextFormat("%s: $%d", T(L_CREDITS), game.money), 20, 20, 16,
            YELLOW);

  Rectangle langBtn = {(float)Constants::SCREEN_WIDTH - 150.0f, 14.0f, 130.0f,
                       26.0f};
  bool langHover = CheckCollisionPointRec(mouse, langBtn);

  int langAvailCount = 0;
  for (int i = 0; i < LANG_COUNT; ++i)
    if (g_langAvail[i])
      langAvailCount++;
  bool langOk = (langAvailCount > 1);
  DrawRectangleRec(langBtn, langHover && langOk ? Fade(GOLD, 0.25f)
                                                : Fade(DARKGRAY, 0.4f));
  DrawRectangleLinesEx(langBtn, 1.0f, langOk ? GOLD : GRAY);
  DrawTextL(TextFormat("%s: %s", T(L_LANG), LANG_NATIVE_NAME[(int)g_lang]),
            (int)langBtn.x + 8, (int)langBtn.y + 6, 13, langOk ? GOLD : GRAY);
  if (langOk && langHover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {

    for (int step = 1; step <= LANG_COUNT; ++step) {
      Language nxt = (Language)(((int)g_lang + step) % LANG_COUNT);
      if (LangAvailable(nxt)) {
        g_lang = nxt;
        Audio::PlayUi();
        SaveSettings();
        break;
      }
    }
  }

  if (!langOk) {
    DrawText("(no CJK font found)", (int)langBtn.x - 4, (int)langBtn.y + 30, 10,
             GRAY);
  } else if (langAvailCount < LANG_COUNT) {
    DrawText("(add ui_font.ttf for all languages)", (int)langBtn.x - 100,
             (int)langBtn.y + 30, 10, Fade(GRAY, 0.8f));
  }

  struct TabDef {
    LobbyTab tab;
    Rectangle rect;
    LocKey label;
  };

  TabDef tabs[5] = {
      {LobbyTab::Deploy, {(float)cx - 466.0f, 78.0f, 180.0f, 32.0f}, L_DEPLOY},
      {LobbyTab::Stash, {(float)cx - 278.0f, 78.0f, 180.0f, 32.0f}, L_STASH},
      {LobbyTab::Market, {(float)cx - 90.0f, 78.0f, 180.0f, 32.0f}, L_MARKET},
      {LobbyTab::Stats, {(float)cx + 98.0f, 78.0f, 180.0f, 32.0f}, L_STATS},
      {LobbyTab::Settings,
       {(float)cx + 286.0f, 78.0f, 180.0f, 32.0f},
       L_SETTINGS},
  };
  for (const auto &t : tabs) {
    bool active = (t.tab == tab);
    bool hover = CheckCollisionPointRec(mouse, t.rect);
    DrawRectangleRec(
        t.rect, active ? Fade(GOLD, 0.25f)
                       : (hover ? Fade(GRAY, 0.3f) : Fade(DARKGRAY, 0.3f)));
    DrawRectangleLinesEx(t.rect, active ? 2.0f : 1.0f, active ? GOLD : GRAY);
    int tw = MeasureTextL(T(t.label), 16);
    DrawTextL(T(t.label), (int)(t.rect.x + (t.rect.width - tw) / 2.0f),
              (int)t.rect.y + 8, 16, active ? GOLD : LIGHTGRAY);
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
      if (tab != t.tab)
        Audio::PlayUi();
      tab = t.tab;
    }
  }

  if (IsKeyPressed(KEY_TAB) && !RebindActive())
    tab = (LobbyTab)(((int)tab + 1) % 5);

  DrawTextL(T(L_CYCLE), 20, 48, 11, GRAY);
  DrawRectangle(0, 122, Constants::SCREEN_WIDTH, 2, Fade(GRAY, 0.5f));

  std::optional<GameMode> chosen = std::nullopt;
  switch (tab) {
  case LobbyTab::Deploy:
    chosen =
        DrawDeployTab(game, selMap, deployStage, pendingMode, startTutorial);
    break;
  case LobbyTab::Stash:
    DrawStashTab(game, pendingMode);
    break;
  case LobbyTab::Market:
    DrawMarketTab(game);
    break;
  case LobbyTab::Stats:
    DrawStatsTab(game);
    break;
  case LobbyTab::Settings:
    DrawSettingsTab(game);
    break;
  }

  if (game.marketMsgTimer > 0.0f) {
    game.marketMsgTimer -= dt;
    DrawTextL(game.marketMsg.c_str(),
              cx - MeasureTextL(game.marketMsg.c_str(), 20) / 2,
              Constants::SCREEN_HEIGHT - 70, 20, GREEN);
  }
  return chosen;
}
