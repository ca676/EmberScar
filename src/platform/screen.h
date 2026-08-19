// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Window / letterbox management. The game always renders into a fixed
// 1024x720 render texture which is then scaled to fit the window, so no
// gameplay or UI code ever needs to know the real window size.

#pragma once

#include "raylib.h"

namespace Screen {

// Both flags live here rather than in main() so that the settings loader can
// restore them before the window is created.
inline RenderTexture2D g_target{};
inline bool g_fullscreen = false;

// Recomputes the letterbox rectangle for the current window size and points
// raylib's mouse mapping at the virtual 1024x720 canvas.
Rectangle UpdateLetterbox();

// True for BOTH exclusive fullscreen and borderless-windowed. Asking raylib's
// IsWindowFullscreen() alone misses the borderless case and desynchronises the
// UI toggle from reality.
bool IsFullscreenNow();

void ApplyFullscreen(bool on);
void Toggle();

} // namespace Screen
