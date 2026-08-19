// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Swept AABB/circle resolution helpers shared by the player and the AI.

#pragma once

#include "raylib.h"
#include <algorithm>

inline bool ResolveLanding(float &posX, float &posY, float radius, float velY,
                           float dt, const Rectangle &rect) {
  if (velY <= 0.0f)
    return false;
  bool withinX =
      (posX + radius > rect.x) && (posX - radius < rect.x + rect.width);
  if (!withinX)
    return false;
  float prevFootY = posY - velY * dt + radius;
  float currFootY = posY + radius;
  if (prevFootY <= rect.y + 2.0f && currFootY >= rect.y) {
    posY = rect.y - radius;
    return true;
  }
  return false;
}

inline bool SegmentHitsCircle(Vector2 a, Vector2 b, Vector2 c, float r) {
  Vector2 ab = {b.x - a.x, b.y - a.y};
  Vector2 ac = {c.x - a.x, c.y - a.y};
  float len2 = ab.x * ab.x + ab.y * ab.y;
  float t = (len2 > 0.0001f) ? ((ac.x * ab.x + ac.y * ab.y) / len2) : 0.0f;
  t = std::clamp(t, 0.0f, 1.0f);
  Vector2 closest = {a.x + ab.x * t, a.y + ab.y * t};
  float dx = c.x - closest.x, dy = c.y - closest.y;
  return (dx * dx + dy * dy) <= (r * r);
}

inline void ResolveHorizontal(float &posX, float posY, float radius, float velX,
                              const Rectangle &rect) {
  Rectangle bounds = {posX - radius, posY - radius, radius * 2.0f,
                      radius * 2.0f};
  if (!CheckCollisionRecs(bounds, rect))
    return;
  if (velX > 0.0f)
    posX = rect.x - radius;
  else if (velX < 0.0f)
    posX = rect.x + rect.width + radius;
}
