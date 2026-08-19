// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Atlas inspector implementation.

#include "ui/atlas_debug.h"

#include <algorithm>
#include <string>

#include "raylib.h"

#include "core/constants.h"
#include "i18n/localization.h"

void DrawAtlasDebugOverlay(const SpriteAtlas &atlas, int page) {
  ClearBackground(BLACK);

  std::vector<std::string> names;
  names.reserve(atlas.frames.size());
  for (const auto &kv : atlas.frames.items)
    names.push_back(kv.first);

  std::sort(names.begin(), names.end(),
            [](const std::string &a, const std::string &b) {
              auto numOf = [](const std::string &s) -> long {
                size_t i = s.find_last_not_of("0123456789");
                if (i == std::string::npos || i + 1 >= s.size())
                  return -1;
                return std::atol(s.c_str() + i + 1);
              };
              return numOf(a) < numOf(b);
            });

  const int cols = 14;
  const int rows = 8;
  const int perPage = cols * rows;
  int totalPages = (int)((names.size() + perPage - 1) / perPage);
  if (totalPages <= 0)
    totalPages = 1;
  int p = ((page % totalPages) + totalPages) % totalPages;

  const int topMargin = 40;
  const int cellW = Constants::SCREEN_WIDTH / cols;
  const int cellH = (Constants::SCREEN_HEIGHT - topMargin) / rows;

  DrawText(
      TextFormat(
          "ATLAS DEBUG VIEW - PAGE %d/%d   (F3:Close  A/D or Arrow Keys:Page)",
          p + 1, totalPages),
      10, 10, 16, SKYBLUE);

  for (int i = 0; i < perPage; ++i) {
    size_t gi = (size_t)p * perPage + i;
    if (gi >= names.size())
      break;
    const std::string &name = names[gi];
    Rectangle src = atlas.GetFrame(name);
    int col = i % cols;
    int row = i / cols;
    int cellX = col * cellW;
    int cellY = topMargin + row * cellH;

    DrawRectangleLines(cellX, cellY, cellW, cellH, Fade(GRAY, 0.4f));

    if (src.width > 0 && src.height > 0) {
      float scale =
          std::min((cellW - 8) / src.width, (cellH - 22) / src.height);
      scale = std::min(scale, 3.0f);
      Rectangle dst = {cellX + cellW * 0.5f, cellY + (cellH - 16) * 0.5f,
                       src.width * scale, src.height * scale};
      Vector2 origin = {src.width * scale * 0.5f, src.height * scale * 0.5f};
      DrawTexturePro(atlas.texture, src, dst, origin, 0.0f, WHITE);
    }

    std::string label = name;
    size_t us = label.find_last_of('_');
    if (us != std::string::npos)
      label = label.substr(us + 1);
    int tw = MeasureText(label.c_str(), 10);
    DrawText(label.c_str(), cellX + (cellW - tw) / 2, cellY + cellH - 14, 10,
             YELLOW);
  }
}
