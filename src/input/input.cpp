// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Binding tables, action queries and settings persistence.

#include "input/input.h"

#include <algorithm>
#include <cstdio>
#include <string>

#include "audio/audio.h"
#include "i18n/localization.h"
#include "platform/paths.h"
#include "platform/screen.h"

const InputBinding BIND_DEFAULT[ACT_COUNT] = {
    {KEY_A, KEY_LEFT},
    {KEY_D, KEY_RIGHT},
    {KEY_SPACE, KEY_W},
    {KEY_LEFT_SHIFT, BIND_NONE},
    {MouseBind(MOUSE_BUTTON_LEFT), BIND_NONE},
    {KEY_R, BIND_NONE},
    {KEY_F, KEY_E},
    {KEY_TAB, KEY_I},
    {KEY_U, BIND_NONE},
    {KEY_Z, BIND_NONE},
    {MouseBind(MOUSE_BUTTON_MIDDLE), BIND_NONE},
    {KEY_G, BIND_NONE},
    {KEY_H, BIND_NONE},
    {KEY_J, BIND_NONE},
    {KEY_ONE, BIND_NONE},
    {KEY_TWO, BIND_NONE},
    {KEY_THREE, BIND_NONE},
    {KEY_FOUR, BIND_NONE},
    {KEY_FIVE, BIND_NONE},
    {KEY_SIX, BIND_NONE},
    {KEY_M, BIND_NONE},
    {KEY_ESCAPE, BIND_NONE},
    {KEY_N, BIND_NONE},
    {KEY_F3, BIND_NONE},
    {KEY_F11, BIND_NONE},
};

const char *const ACTION_LOC[ACT_COUNT][LANG_COUNT] = {
    {"Move Left", "向左移動", "左に移動", "왼쪽 이동"},
    {"Move Right", "向右移動", "右に移動", "오른쪽 이동"},
    {"Jump", "跳躍", "ジャンプ", "점프"},
    {"Sprint", "衝刺", "ダッシュ", "질주"},
    {"Fire", "射擊", "射撃", "사격"},
    {"Reload", "裝填", "リロード", "재장전"},
    {"Interact / Loot", "互動·搜刮", "調べる・回収", "상호작용·수색"},
    {"Inventory", "背包", "バックパック", "가방"},
    {"Unstuck", "脫困", "脱出", "탈출"},
    {"Toggle Ammo Type", "切換彈種", "弾種切替", "탄종 전환"},
    {"Map Ping", "地圖標記", "マップ表示", "맵 표시"},
    {"Throw Frag", "投擲破片", "破片手榴弾", "파편 수류탄"},
    {"Throw Flash", "投擲閃光", "閃光弾", "섬광탄"},
    {"Throw Smoke", "投擲煙霧", "発煙弾", "연막탄"},
    {"Use Bandage", "使用繃帶", "包帯", "붕대"},
    {"Use Medkit", "使用醫療包", "メディキット", "구급낭"},
    {"Use Splint", "使用夾板", "添え木", "부목"},
    {"Use Painkiller", "使用止痛藥", "鎮痛剤", "진통제"},
    {"Use Ration", "使用軍糧", "レーション", "전투식량"},
    {"Drink Water", "飲用水", "飲料水", "식수"},
    {"Abandon Raid", "放棄戰局", "作戦放棄", "작전 포기"},
    {"Skip Tutorial", "跳過教學", "チュートリアル省略", "튜토리얼 건너뛰기"},
    {"Mute Audio", "靜音", "ミュート", "음소거"},
    {"Atlas Debug View", "素材除錯檢視", "アトラス確認", "아틀라스 확인"},
    {"Fullscreen", "全螢幕", "フルスクリーン", "전체 화면"},
};

void AppendExtraGlyphs(std::string &out) {
  for (int a = 0; a < ACT_COUNT; ++a)
    for (int l = 0; l < LANG_COUNT; ++l)
      out += ACTION_LOC[a][l];
}

const char *BindName(int code) {
  if (code == BIND_NONE)
    return "--";
  if (IsMouseBind(code)) {
    switch (BindButton(code)) {
    case MOUSE_BUTTON_LEFT:
      return "Mouse L";
    case MOUSE_BUTTON_RIGHT:
      return "Mouse R";
    case MOUSE_BUTTON_MIDDLE:
      return "Mouse M";
    case MOUSE_BUTTON_SIDE:
      return "Mouse 4";
    case MOUSE_BUTTON_EXTRA:
      return "Mouse 5";
    default:
      return "Mouse ?";
    }
  }
  switch (code) {
  case KEY_SPACE:
    return "Space";
  case KEY_ESCAPE:
    return "Esc";
  case KEY_ENTER:
    return "Enter";
  case KEY_TAB:
    return "Tab";
  case KEY_BACKSPACE:
    return "Backspace";
  case KEY_INSERT:
    return "Insert";
  case KEY_DELETE:
    return "Delete";
  case KEY_RIGHT:
    return "Right";
  case KEY_LEFT:
    return "Left";
  case KEY_DOWN:
    return "Down";
  case KEY_UP:
    return "Up";
  case KEY_PAGE_UP:
    return "PgUp";
  case KEY_PAGE_DOWN:
    return "PgDn";
  case KEY_HOME:
    return "Home";
  case KEY_END:
    return "End";
  case KEY_LEFT_SHIFT:
    return "L Shift";
  case KEY_RIGHT_SHIFT:
    return "R Shift";
  case KEY_LEFT_CONTROL:
    return "L Ctrl";
  case KEY_RIGHT_CONTROL:
    return "R Ctrl";
  case KEY_LEFT_ALT:
    return "L Alt";
  case KEY_RIGHT_ALT:
    return "R Alt";
  case KEY_CAPS_LOCK:
    return "CapsLk";
  case KEY_GRAVE:
    return "`";
  case KEY_MINUS:
    return "-";
  case KEY_EQUAL:
    return "=";
  case KEY_LEFT_BRACKET:
    return "[";
  case KEY_RIGHT_BRACKET:
    return "]";
  case KEY_BACKSLASH:
    return "\\";
  case KEY_SEMICOLON:
    return ";";
  case KEY_APOSTROPHE:
    return "'";
  case KEY_COMMA:
    return ",";
  case KEY_PERIOD:
    return ".";
  case KEY_SLASH:
    return "/";
  default:
    break;
  }
  // 輪替緩衝區：同一句格式化字串裡連叫好幾次 BindName 也不會互相覆蓋。
  static char pool[8][12];
  static int slot = 0;
  char *buf = pool[slot];
  slot = (slot + 1) % 8;

  if (code >= KEY_A && code <= KEY_Z) {
    buf[0] = (char)code;
    buf[1] = '\0';
    return buf;
  }
  if (code >= KEY_ZERO && code <= KEY_NINE) {
    buf[0] = (char)code;
    buf[1] = '\0';
    return buf;
  }
  if (code >= KEY_F1 && code <= KEY_F12) {
    std::snprintf(buf, sizeof(pool[0]), "F%d", code - KEY_F1 + 1);
    return buf;
  }
  if (code >= KEY_KP_0 && code <= KEY_KP_9) {
    std::snprintf(buf, sizeof(pool[0]), "Num%d", code - KEY_KP_0);
    return buf;
  }
  std::snprintf(buf, sizeof(pool[0]), "#%d", code);
  return buf;
}

bool BindDown(int code) {
  if (code == BIND_NONE)
    return false;
  return IsMouseBind(code) ? IsMouseButtonDown(BindButton(code))
                           : IsKeyDown(code);
}
bool BindPressed(int code) {
  if (code == BIND_NONE)
    return false;
  return IsMouseBind(code) ? IsMouseButtonPressed(BindButton(code))
                           : IsKeyPressed(code);
}

bool ActionDown(InputAction a) {
  if (RebindActive())
    return false;
  return BindDown(g_bind[a].primary) || BindDown(g_bind[a].alt);
}
bool ActionPressed(InputAction a) {
  if (RebindActive())
    return false;
  return BindPressed(g_bind[a].primary) || BindPressed(g_bind[a].alt);
}

namespace {
constexpr const char *SETTINGS_FILE = "settings.dat";
// 版本 1 = 帶著「按鍵綁定改不了」那個 bug 的舊版所寫出來的檔案。
// 版本 2 起才有辦法寫出正確的自訂綁定，所以讀到 1 的時候要把綁定段整段重來。
constexpr int SETTINGS_VERSION = 2;
} // namespace

// 設定檔改寫成「先寫暫存檔、成功後才 rename」。
// 直接覆寫原檔的話，只要在寫入途中斷電或當機，玩家拿到的就是半截檔案——
// 而且下次開機讀進來還是半截的，等於設定永久壞掉。rename 在同一個檔案系統上
// 是原子操作，所以最差的情況只是這次的變更沒存到，舊設定完好無損。
void SaveSettings() {
  const std::string finalPath = Paths::ConfigFile(SETTINGS_FILE);
  const std::string tempPath = finalPath + ".tmp";

  FILE *f = fopen(tempPath.c_str(), "w");
  if (f == nullptr) {
    TraceLog(LOG_WARNING, "SETTINGS: cannot write '%s'", tempPath.c_str());
    return;
  }

  fprintf(f, "version %d\n", SETTINGS_VERSION);
  for (int a = 0; a < ACT_COUNT; ++a)
    fprintf(f, "bind %d %d %d\n", a, g_bind[a].primary, g_bind[a].alt);
  fprintf(f, "mute %d\n", Audio::g_audio.muted ? 1 : 0);
  fprintf(f, "volume %g\n", (double)Audio::g_audio.masterVolume);
  fprintf(f, "lang %d\n", (int)g_lang);
  fprintf(f, "fullscreen %d\n", Screen::g_fullscreen ? 1 : 0);

  // ferror() 要在 fclose() 之前問；fclose() 本身也會回報緩衝區 flush 失敗
  // （磁碟滿了通常是在這一步才浮出來），兩個都要檢查。
  const bool writeFailed = (ferror(f) != 0);
  const bool closeFailed = (fclose(f) != 0);
  if (writeFailed || closeFailed) {
    TraceLog(LOG_WARNING, "SETTINGS: write to '%s' failed", tempPath.c_str());
    remove(tempPath.c_str());
    return;
  }

  // Windows 的 rename() 碰到既有檔案會失敗，所以先移除。這中間有一小段
  // 「舊檔已刪、新檔未就位」的空窗，但暫存檔此時已經是完整內容，
  // 最差也只是回到預設值，不會讀到壞檔。
  remove(finalPath.c_str());
  if (rename(tempPath.c_str(), finalPath.c_str()) != 0) {
    TraceLog(LOG_WARNING, "SETTINGS: cannot replace '%s'", finalPath.c_str());
    remove(tempPath.c_str());
  }
}

void ResetBindings() {
  for (int a = 0; a < ACT_COUNT; ++a)
    g_bind[a] = BIND_DEFAULT[a];
}

void LoadSettings() {
  ResetBindings();

  // 先找新的位置；找不到再退回舊版寫在工作目錄的那一份，
  // 讓從舊版升上來的玩家不會突然發現按鍵設定全沒了。
  // 讀到舊檔之後下面照樣會 SaveSettings()，自然就搬到新位置了。
  std::string path = Paths::ConfigFile(SETTINGS_FILE);
  FILE *f = fopen(path.c_str(), "r");
  if (f == nullptr) {
    path = Paths::LegacyConfigFile(SETTINGS_FILE);
    f = fopen(path.c_str(), "r");
  }
  if (f == nullptr)
    return;
  int fileVersion = 0;
  char line[256];
  while (fgets(line, (int)sizeof(line), f) != nullptr) {
    int a = -1, p = 0, s = 0, iv = 0;
    float v = 1.0f;
    if (sscanf(line, "version %d", &iv) == 1) {
      fileVersion = iv;
    } else if (sscanf(line, "bind %d %d %d", &a, &p, &s) == 3) {
      if (a >= 0 && a < ACT_COUNT) {
        g_bind[a].primary = p;
        g_bind[a].alt = s;
      }
    } else if (sscanf(line, "mute %d", &iv) == 1) {
      Audio::g_audio.SetMuted(iv != 0);
    } else if (sscanf(line, "volume %f", &v) == 1) {
      Audio::g_audio.masterVolume = std::min(1.0f, std::max(0.0f, v));
    } else if (sscanf(line, "lang %d", &iv) == 1) {
      if (iv >= 0 && iv < LANG_COUNT && g_langAvail[iv])
        g_lang = (Language)iv;
    } else if (sscanf(line, "fullscreen %d", &iv) == 1) {

      Screen::g_fullscreen = (iv != 0);
    }
  }
  fclose(f);

  // 【修正：沿用舊設定檔的人依然鍵盤沒反應】
  // 舊版的重新綁定只可能寫出兩種結果：某一格變成 Mouse L，以及被 ClearConflicts
  // 掃到的其他格變成未綁定。也就是說版本 1 檔案裡的綁定段，不是預設值就是壞的，
  // 沒有「玩家真的成功自訂過」這種情況（那個路徑當時根本走不通）。
  // 所以讀到版本 1 就把綁定整段還原成預設，並立刻改寫成版本 2；音量、靜音、
  // 語言、全螢幕這些沒被 bug 波及的設定則原樣保留。
  // 這一步是必要的：只修程式而不管檔案的話，已經踩到 bug 的玩家換上新版之後
  // 讀進來的還是那份被清空的綁定，症狀完全不會消失。
  if (fileVersion < SETTINGS_VERSION) {
    ResetBindings();
    SaveSettings();
    return;
  }

  // 保險絲：萬一綁定檔以任何預料外的方式壞成「一個動作都按不了」，
  // 直接還原預設，不要把玩家鎖在一個動不了的遊戲裡。
  bool anyBound = false;
  for (int a = 0; a < ACT_COUNT; ++a) {
    if (g_bind[a].primary != BIND_NONE || g_bind[a].alt != BIND_NONE) {
      anyBound = true;
      break;
    }
  }
  if (!anyBound) {
    ResetBindings();
    SaveSettings();
  }
}

void ClearConflicts(int code, int exceptAction, int exceptSlot) {
  if (code == BIND_NONE)
    return;
  for (int a = 0; a < ACT_COUNT; ++a) {
    if (g_bind[a].primary == code && !(a == exceptAction && exceptSlot == 0))
      g_bind[a].primary = BIND_NONE;
    if (g_bind[a].alt == code && !(a == exceptAction && exceptSlot == 1))
      g_bind[a].alt = BIND_NONE;
  }
}

bool UpdateRebindCapture() {
  if (!RebindActive())
    return false;
  int action = g_rebindSlot / 2;
  int slot = g_rebindSlot % 2;

  // 【修正：設定頁改不了按鍵】
  // DrawSettingsTab 是先偵測「滑鼠點到欄位」把 g_rebindSlot
  // 設起來，然後在同一次 呼叫的最後才跑到這裡。問題是
  // IsMouseButtonPressed(LEFT) 在整幀之內都維持為真，
  // 所以舊版會立刻把「剛剛那一下開啟用的點擊」自己當成新綁定抓走：
  //   1. 不管點哪一格，結果永遠是 Mouse L，玩家想按的鍵根本沒機會輸入
  //   2. 更糟的是 ClearConflicts 會把原本綁 Mouse L 的「射擊」清成未綁定
  //   3. 再點下一格，上一格又會被清成未綁定——點幾次就毀幾個動作
  // 這些結果會存進 settings.dat，於是重開遊戲也救不回來；等到 WASD 全被清光，
  // 進戰局就會變成「鍵盤完全沒反應」（大廳的 1/2/T/TAB 走的是另一條原始按鍵
  // 判斷，所以還能動，才顯得像是只有戰局壞掉）。
  // 修法：等所有滑鼠鍵都放開之後，才開始接受輸入。
  if (!g_rebindArmed) {
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) ||
        IsMouseButtonDown(MOUSE_BUTTON_RIGHT) ||
        IsMouseButtonDown(MOUSE_BUTTON_MIDDLE) ||
        IsMouseButtonDown(MOUSE_BUTTON_SIDE) ||
        IsMouseButtonDown(MOUSE_BUTTON_EXTRA))
      return false;
    g_rebindArmed = true;
    return false; // 備妥的這一幀本身不判定，避免殘留的按下狀態被誤收
  }

  if (IsKeyPressed(KEY_ESCAPE)) {
    CancelRebind();
    return false;
  }

  if (IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_BACKSPACE)) {
    if (slot == 0)
      g_bind[action].primary = BIND_NONE;
    else
      g_bind[action].alt = BIND_NONE;
    CancelRebind();
    return true;
  }

  int captured = BIND_NONE;

  int k = GetKeyPressed();
  if (k != 0)
    captured = k;
  if (captured == BIND_NONE) {
    const int mbs[] = {MOUSE_BUTTON_LEFT, MOUSE_BUTTON_RIGHT,
                       MOUSE_BUTTON_MIDDLE, MOUSE_BUTTON_SIDE,
                       MOUSE_BUTTON_EXTRA};
    for (int b : mbs) {
      if (IsMouseButtonPressed(b)) {
        captured = MouseBind(b);
        break;
      }
    }
  }
  if (captured == BIND_NONE)
    return false;

  ClearConflicts(captured, action, slot);
  if (slot == 0)
    g_bind[action].primary = captured;
  else
    g_bind[action].alt = captured;
  CancelRebind();
  return true;
}
