// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Implementation of the letterbox / fullscreen helpers.

#include "platform/screen.h"

#include <algorithm>

#include "core/constants.h"

namespace Screen {

Rectangle UpdateLetterbox() {
  const float vw = (float)Constants::SCREEN_WIDTH;
  const float vh = (float)Constants::SCREEN_HEIGHT;
  const float rw = (float)GetRenderWidth();
  const float rh = (float)GetRenderHeight();
  const float scale = std::min(rw / vw, rh / vh);
  const float dw = vw * scale;
  const float dh = vh * scale;
  const float ox = (rw - dw) * 0.5f;
  const float oy = (rh - dh) * 0.5f;

  SetMouseOffset((int)-ox, (int)-oy);
  SetMouseScale(1.0f / scale, 1.0f / scale);
  return Rectangle{ox, oy, dw, dh};
}

// 「現在是不是全螢幕」的統一查詢。
// 舊版只問 IsWindowFullscreen()，那個函式只回報
// FLAG_FULLSCREEN_MODE（獨佔全螢幕）， 改用無邊框之後必須連
// FLAG_BORDERLESS_WINDOWED_MODE 一起看，否則狀態會對不起來 （按鈕顯示 OFF
// 但畫面已經是全螢幕，再按一次也切不回去）。
bool IsFullscreenNow() {
  return IsWindowFullscreen() || IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
}

// 【修正：全螢幕之後鍵盤沒反應】
// 舊版走的是 raylib 的 ToggleFullscreen()，那是「獨佔全螢幕」：它會去改顯示器的
// 顯示模式，好讓螢幕解析度符合視窗大小（舊版還先 SetWindowSize
// 成螢幕尺寸再切）。 這種模式切換在 Windows
// 上很容易讓視窗掉失輸入焦點——畫面看起來好好的、滑鼠位置
// 也還在動，但鍵盤事件全部進不來。大廳幾乎都用滑鼠操作所以感覺不出來，一進戰局
// 需要 WASD 才會發現「鍵盤沒反應」。
//
// 改用 ToggleBorderlessWindowed()：不動顯示器模式，只是把視窗變成鋪滿螢幕的
// 無邊框視窗。本作本來就是先畫到 1024x720 的 RenderTexture 再做 letterbox
// 縮放，
// 完全不需要真的去改螢幕解析度，所以這個模式在功能上沒有任何損失，卻少掉整類
// 模式切換造成的焦點/驅動問題。切換後再補一次 SetWindowFocused() 當保險。
void ApplyFullscreen(bool on) {
  if (on == IsFullscreenNow())
    return;
  if (on) {
    ToggleBorderlessWindowed();
  } else {
    if (IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE))
      ToggleBorderlessWindowed();
    // 舊設定檔可能讓程式起在獨佔全螢幕，這裡一併收乾淨
    if (IsWindowFullscreen())
      ToggleFullscreen();
    SetWindowSize(Constants::SCREEN_WIDTH, Constants::SCREEN_HEIGHT);
    const int mon = GetCurrentMonitor();
    SetWindowPosition((GetMonitorWidth(mon) - Constants::SCREEN_WIDTH) / 2,
                      (GetMonitorHeight(mon) - Constants::SCREEN_HEIGHT) / 2);
  }
  SetWindowFocused();
  g_fullscreen = IsFullscreenNow();
}

void Toggle() { ApplyFullscreen(!IsFullscreenNow()); }

} // namespace Screen
