// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Developer-only atlas inspector (default key: bound to ACT_ATLAS_DEBUG).

#pragma once

#include "game/sprite_atlas.h"

// Draws one page of the sprite atlas with frame names and rectangles, for
// checking that the frame table still matches the artwork.
void DrawAtlasDebugOverlay(const SpriteAtlas &atlas, int page);
