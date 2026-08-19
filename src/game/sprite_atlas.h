// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Texture atlas lookup. Sprite source rectangles are baked into a static
// table (see sprite_atlas.cpp) and resolved by name through a FlatMap.

#pragma once

#include <string>
#include <string_view>

#include "raylib.h"

#include "core/compiler.h"
#include "core/flat_map.h"

struct SpriteFrameDef {
  const char *name;
  short x, y, w, h;
};

// Defined in sprite_atlas.cpp.
extern const SpriteFrameDef kSpriteFrames[];
extern const int kSpriteFrameCount;

class SpriteAtlas {
public:
  SpriteAtlas() = default;
  ~SpriteAtlas() { Unload(); }

  // Decodes the embedded atlas PNG and builds the name -> source-rect table.
  // Returns false if the texture could not be uploaded; the caller is expected
  // to treat that as fatal.
  COLD NOINLINE bool Load();

  // Non-copyable: the destructor owns a GPU texture handle.
  SpriteAtlas(const SpriteAtlas &) = delete;
  SpriteAtlas &operator=(const SpriteAtlas &) = delete;

  // Releases the GPU texture. Must be called while the GL context is still
  // alive, i.e. before CloseWindow(); the destructor would otherwise run too
  // late for a stack object in main().
  void Unload() {
    if (texture.id != 0) {
      UnloadTexture(texture);
      texture = Texture2D{};
    }
  }

  Rectangle GetFrame(std::string_view name) const {
    const Rectangle *r = frames.Find(name);
    return (r != nullptr) ? *r : Rectangle{0, 0, 0, 0};
  }

  void DrawFrame(std::string_view name, Vector2 pos, float scale = 1.0f,
                 bool flipX = false, Color tint = WHITE) const {
    if (texture.id == 0)
      return;
    Rectangle src = GetFrame(name);
    if (src.width <= 0 || src.height <= 0)
      return;

    Vector2 origin = {(src.width * scale) * 0.5f, (src.height * scale) * 0.5f};
    Rectangle dst = {pos.x, pos.y, src.width * scale, src.height * scale};
    if (flipX)
      src.width = -src.width;
    DrawTexturePro(texture, src, dst, origin, 0.0f, tint);
  }

  void DrawFrameFit(std::string_view name, Vector2 pos, float targetHeight,
                    bool flipX = false, Color tint = WHITE) const {
    Rectangle src = GetFrame(name);
    if (src.height <= 0)
      return;
    float scale = targetHeight / src.height;
    DrawFrame(name, pos, scale, flipX, tint);
  }

  void DrawComposite(std::string_view topFrame, std::string_view botFrame,
                     Vector2 pos, float scale = 1.0f, bool flipX = false,
                     Color tint = WHITE) const {
    if (texture.id == 0)
      return;
    Rectangle botSrc = GetFrame(botFrame);
    Rectangle topSrc = GetFrame(topFrame);
    if (botSrc.width <= 0 || botSrc.height <= 0)
      return;

    Vector2 botPos = {pos.x, pos.y + topSrc.height * scale * 0.5f};
    Vector2 botOrigin = {botSrc.width * scale * 0.5f,
                         botSrc.height * scale * 0.5f};
    Rectangle botDst = {botPos.x, botPos.y, botSrc.width * scale,
                        botSrc.height * scale};
    if (flipX)
      botSrc.width = -botSrc.width;
    DrawTexturePro(texture, botSrc, botDst, botOrigin, 0.0f, tint);

    if (topSrc.width > 0 && topSrc.height > 0) {
      Vector2 topPos = {pos.x, pos.y - botSrc.height * scale * 0.5f};
      Vector2 topOrigin = {topSrc.width * scale * 0.5f,
                           topSrc.height * scale * 0.5f};
      Rectangle topDst = {topPos.x, topPos.y, topSrc.width * scale,
                          topSrc.height * scale};
      if (flipX)
        topSrc.width = -topSrc.width;
      DrawTexturePro(texture, topSrc, topDst, topOrigin, 0.0f, tint);
    }
  }

  Texture2D texture{};
  FlatMap<Rectangle> frames;
};
