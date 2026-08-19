// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Rebindable input. Every gameplay key goes through an InputAction rather
// than a raw raylib key code, so the settings screen can remap anything.
// A bind code is either a raylib key code or BIND_MOUSE_FLAG | button.

#pragma once

#include <string>

#include "raylib.h"

#include "i18n/localization.h"

constexpr int BIND_NONE = 0;
constexpr int BIND_MOUSE_FLAG = 0x10000;
inline int MouseBind(int button) { return BIND_MOUSE_FLAG | button; }
inline bool IsMouseBind(int code) { return (code & BIND_MOUSE_FLAG) != 0; }
inline int BindButton(int code) { return code & 0xFFFF; }

enum InputAction {
  ACT_MOVE_LEFT = 0,
  ACT_MOVE_RIGHT,
  ACT_JUMP,
  ACT_SPRINT,
  ACT_FIRE,
  ACT_RELOAD,
  ACT_INTERACT,
  ACT_INVENTORY,
  ACT_UNSTUCK,
  ACT_AMMO_TOGGLE,
  ACT_PING,
  ACT_THROW_FRAG,
  ACT_THROW_FLASH,
  ACT_THROW_SMOKE,
  ACT_USE_BANDAGE,
  ACT_USE_MEDKIT,
  ACT_USE_SPLINT,
  ACT_USE_PAINKILLER,
  ACT_USE_RATION,
  ACT_USE_WATER,
  ACT_ABANDON,
  ACT_SKIP_TUTORIAL,
  ACT_MUTE,
  ACT_ATLAS_DEBUG,
  // 【新增】全螢幕切換。原本寫死成 F11，玩家找不到／記錯是哪一顆鍵時完全沒有
  // 補救途徑；改成正式的動作之後就能在設定頁改成自己順手的鍵（預設仍是 F11）。
  // 走 ActionPressed 還有一個附帶好處：重新綁定進行中它會回傳 false，不會發生
  // 「正在抓按鍵，結果按下去的同時畫面也切成全螢幕」這種打架情況。
  ACT_FULLSCREEN,
  ACT_COUNT
};

struct InputBinding {
  int primary = BIND_NONE;
  int alt = BIND_NONE;
};

// Factory defaults, defined in input.cpp.
extern const InputBinding BIND_DEFAULT[ACT_COUNT];

// Live bindings. Loaded from disk at start-up, mutated by the settings screen.
inline InputBinding g_bind[ACT_COUNT];

// Localised action names for the key-binding screen, indexed
// [action][language].
extern const char *const ACTION_LOC[ACT_COUNT][LANG_COUNT];

// Adds every glyph used by ACTION_LOC to `out`, so the font loader knows which
// codepoints it has to bake into the atlas.
void AppendExtraGlyphs(std::string &out);

// Human-readable label for a bind code ("W", "Mouse L", "--" when unbound).
// The returned pointer is to static storage; do not free it.
const char *BindName(int code);

bool BindDown(int code);
bool BindPressed(int code);

inline int g_rebindSlot = -1;
// 「這次的抓鍵是否已經備妥」。開啟欄位的那一下點擊必須先放開，才開始接受輸入。
inline bool g_rebindArmed = false;

inline bool RebindActive() { return g_rebindSlot >= 0; }

// 開啟某個欄位的重新綁定。一律走這個函式，才不會漏掉 g_rebindArmed 的重設。
inline void BeginRebind(int slotIndex) {
  g_rebindSlot = slotIndex;
  g_rebindArmed = false;
}
inline void CancelRebind() {
  g_rebindSlot = -1;
  g_rebindArmed = false;
}

// Action queries. Both deliberately return false while a rebind capture is in
// progress, so the key being captured cannot also trigger gameplay.
bool ActionDown(InputAction a);
bool ActionPressed(InputAction a);

// Persistence. Settings live in the per-user configuration directory, not next
// to the executable -- see platform/paths.h.
void SaveSettings();
void LoadSettings();
void ResetBindings();

// Clears `code` from every slot except the one being edited, so a key can only
// ever be bound to one action at a time.
void ClearConflicts(int code, int exceptAction, int exceptSlot);

// Consumes one frame of rebind input. Returns true when a binding changed.
bool UpdateRebindCapture();
