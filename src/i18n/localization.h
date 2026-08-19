// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Four-language UI strings (EN / ZH / JA / KO) plus the CJK font loader.
// Text is looked up with T(key); a language is only selectable if the font
// that was found can actually render it.

#pragma once

#include <string>

#include "raylib.h"

enum class Language { EN, ZH, JA, KO };
constexpr int LANG_COUNT = 4;

enum LocKey {
  L_TITLE,
  L_CREDITS,
  L_DEPLOY,
  L_STASH,
  L_MARKET,
  L_CYCLE,
  L_SELECT_MODE,
  L_SELECT_ZONE,
  L_TIER,
  L_HOSTILES,
  L_BOSS,
  L_LOCKED,
  L_UNLOCK_RAIDS,
  L_MIN_RAID,
  L_TACTICAL,
  L_TACTICAL_1,
  L_TACTICAL_2,
  L_TACTICAL_3,
  L_COVERT,
  L_COVERT_1,
  L_COVERT_2,
  L_COVERT_3,
  L_EQUIPPED,
  L_WEAPON,
  L_ARMOR,
  L_HELMET,
  L_NONE,
  L_STASH_HINT,
  L_STASH_EMPTY,
  L_EQUIP,
  L_BUY_HINT,
  L_SELL,
  L_SELL_ALL,
  L_NO_VALUABLES,
  L_BACK_HINT,
  L_LANG,
  L_TUTORIAL_BTN,
  L_STATS,
  L_UNLOCK_PROG,
  L_M_KILL,
  L_M_LOOT,
  L_M_NOMED,
  L_CONTRACTS,
  L_NEED_TUTORIAL,
  L_TUTORIAL_TAG,

  L_SETTINGS,
  L_KEYBINDS,
  L_AUDIO,
  L_MASTER_VOL,
  L_MUTE,
  L_RESET_DEFAULTS,
  L_PRESS_KEY,
  L_REBIND_HINT,
  L_REBIND_CANCEL,

  L_OP_RECORD,
  L_S_DEPLOYED,
  L_S_COMPLETED,
  L_S_EXFILS,
  L_S_RATE,
  L_S_KILLS,
  L_S_BEST,
  L_S_XP,
  L_EXFIL_RATE,
  L_ACHIEVEMENTS,
  L_ACH_FIRST,
  L_ACH_VETERAN,
  L_ACH_BIGSCORE,
  L_ACH_BOSS,
  LOC_COUNT
};

// The localisation table lives in localization.cpp: one row per LocKey, one
// column per Language, in enum order.
extern const char *const LOC[LOC_COUNT][LANG_COUNT];

inline Language g_lang = Language::EN;
inline Font g_uiFont{};
inline bool g_uiFontReady = false;

inline const char *T(LocKey k) { return LOC[k][(int)g_lang]; }

extern const char *const LANG_NATIVE_NAME[LANG_COUNT];

inline bool g_langAvail[LANG_COUNT] = {true, false, false, false};
inline bool CjkAvailable() { return g_uiFontReady; }
inline bool LangAvailable(Language l) { return g_langAvail[(int)l]; }

void AppendExtraGlyphs(std::string &out);

// Loads a CJK-capable UI font from the first usable system font found, and
// records which languages that font can actually render (g_langAvail).
void LoadUiFont();

// Releases the UI font. Must run before CloseWindow().
void UnloadUiFont();

// DrawText / MeasureText wrappers that use the loaded UI font when available
// and fall back to raylib's built-in ASCII font otherwise.
void DrawTextL(const char *text, int x, int y, int size, Color color);
int MeasureTextL(const char *text, int size);
