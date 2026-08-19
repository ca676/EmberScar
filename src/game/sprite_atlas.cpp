// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Sprite frame table and atlas loading.
// The frame coordinates are generated from the source spritesheet; do not
// edit them by hand without regenerating assets/spritesheet.h as well.

#include "game/sprite_atlas.h"

#include <iterator>
#include <string>

#include "spritesheet.h"

const SpriteFrameDef kSpriteFrames[] = {
    {"sprite_0", 4, 9, 83, 77},         {"sprite_1", 96, 8, 85, 78},
    {"sprite_11", 1283, 4, 90, 82},     {"sprite_114", 187, 239, 91, 91},
    {"sprite_115", 0, 240, 89, 90},     {"sprite_116", 375, 246, 80, 84},
    {"sprite_12", 1376, 4, 91, 82},     {"sprite_126", 1284, 270, 75, 63},
    {"sprite_143", 25, 348, 110, 51},   {"sprite_144", 160, 339, 85, 63},
    {"sprite_145", 268, 351, 111, 39},  {"sprite_146", 397, 336, 97, 69},
    {"sprite_151", 1170, 338, 72, 79},  {"sprite_152", 1260, 338, 77, 79},
    {"sprite_153", 1358, 338, 73, 79},  {"sprite_154", 1453, 338, 74, 79},
    {"sprite_156", 1557, 361, 55, 81},  {"sprite_157", 1627, 361, 45, 81},
    {"sprite_158", 1683, 362, 38, 80},  {"sprite_159", 1737, 362, 33, 80},
    {"sprite_160", 1780, 362, 37, 80},  {"sprite_164", 2220, 361, 54, 81},
    {"sprite_167", 13, 413, 55, 88},    {"sprite_168", 87, 413, 48, 88},
    {"sprite_169", 149, 415, 38, 86},   {"sprite_170", 203, 415, 35, 86},
    {"sprite_171", 249, 415, 40, 86},   {"sprite_173", 417, 427, 58, 73},
    {"sprite_177", 790, 421, 89, 80},   {"sprite_178", 883, 420, 89, 148},
    {"sprite_179", 976, 421, 92, 80},   {"sprite_180", 1077, 425, 82, 76},
    {"sprite_182", 1258, 428, 84, 71},  {"sprite_183", 1366, 426, 58, 74},
    {"sprite_194", 712, 448, 65, 52},   {"sprite_2", 192, 9, 85, 77},
    {"sprite_200", 87, 503, 53, 85},    {"sprite_201", 149, 503, 38, 86},
    {"sprite_202", 203, 506, 35, 83},   {"sprite_203", 251, 505, 38, 83},
    {"sprite_205", 604, 509, 37, 80},   {"sprite_206", 977, 508, 93, 59},
    {"sprite_217", 790, 516, 87, 47},   {"sprite_25", 733, 25, 42, 36},
    {"sprite_257", 1257, 574, 37, 37},  {"sprite_26", 778, 25, 43, 36},
    {"sprite_266", 926, 582, 5, 19},    {"sprite_27", 1008, 29, 42, 33},
    {"sprite_271", 1169, 577, 31, 34},  {"sprite_272", 1212, 576, 34, 35},
    {"sprite_274", 1494, 581, 34, 25},  {"sprite_28", 1053, 29, 43, 33},
    {"sprite_29", 1100, 31, 44, 31},    {"sprite_3", 286, 9, 82, 77},
    {"sprite_30", 1145, 31, 40, 31},    {"sprite_302", 587, 638, 144, 163},
    {"sprite_31", 1192, 31, 43, 31},    {"sprite_316", 431, 647, 89, 130},
    {"sprite_32", 1237, 31, 35, 31},    {"sprite_320", 1089, 641, 10, 10},
    {"sprite_338", 783, 658, 116, 119}, {"sprite_341", 1124, 680, 89, 96},
    {"sprite_342", 1233, 684, 79, 92},  {"sprite_343", 1322, 683, 72, 90},
    {"sprite_4", 376, 9, 85, 77},       {"sprite_47", 2, 88, 85, 79},
    {"sprite_48", 93, 88, 89, 79},      {"sprite_49", 187, 88, 89, 79},
    {"sprite_5", 470, 9, 68, 77},       {"sprite_50", 282, 88, 86, 79},
    {"sprite_51", 374, 88, 78, 79},     {"sprite_52", 465, 89, 81, 78},
    {"sprite_53", 561, 88, 81, 79},     {"sprite_54", 654, 88, 71, 79},
    {"sprite_55", 1284, 88, 65, 88},    {"sprite_58", 1537, 99, 63, 85},
    {"sprite_59", 1609, 99, 64, 85},    {"sprite_6", 565, 9, 69, 77},
    {"sprite_60", 1681, 99, 64, 85},    {"sprite_61", 1750, 99, 64, 85},
    {"sprite_62", 1824, 99, 63, 85},    {"sprite_63", 1896, 99, 62, 85},
    {"sprite_64", 1967, 99, 64, 85},    {"sprite_65", 2042, 99, 61, 85},
    {"sprite_66", 2115, 99, 61, 85},    {"sprite_7", 660, 8, 64, 78},
    {"sprite_70", 734, 131, 35, 36},    {"sprite_71", 781, 131, 35, 36},
    {"sprite_74", 915, 128, 42, 57},    {"sprite_75", 963, 130, 38, 55},
    {"sprite_82", 1351, 158, 60, 99},   {"sprite_94", 1012, 190, 41, 38},
    {"sprite_96", 1288, 184, 54, 84},   {"sprite_97", 1428, 186, 88, 89},
    {"sprite_98", 962, 201, 39, 27},
};
const int kSpriteFrameCount = (int)std::size(kSpriteFrames);

bool SpriteAtlas::Load() {
  Image img = LoadImageFromMemory(".png", spritesheet_png, spritesheet_png_len);
  if (img.data == nullptr) {
    TraceLog(LOG_ERROR, "ATLAS: embedded spritesheet PNG failed to decode");
    return false;
  }
  texture = LoadTextureFromImage(img);
  UnloadImage(img);
  if (texture.id == 0) {
    TraceLog(LOG_ERROR, "ATLAS: could not upload the atlas texture");
    return false;
  }

  frames.items.reserve((size_t)kSpriteFrameCount);
  for (int i = 0; i < kSpriteFrameCount; ++i) {
    const SpriteFrameDef &d = kSpriteFrames[i];
    Rectangle r = {(float)d.x, (float)d.y, (float)d.w, (float)d.h};
    frames[std::string(d.name)] = r;
  }

  if (frames.size() == 0) {
    TraceLog(LOG_ERROR, "ATLAS: frame table is empty");
    Unload();
    return false;
  }

  // A frame whose rectangle falls outside the decoded image means the table and
  // the PNG have drifted apart; that shows up in-game as garbled sprites, so
  // say so loudly instead of rendering nonsense.
  for (int i = 0; i < kSpriteFrameCount; ++i) {
    const SpriteFrameDef &d = kSpriteFrames[i];
    if (d.x < 0 || d.y < 0 || d.w <= 0 || d.h <= 0 ||
        d.x + d.w > texture.width || d.y + d.h > texture.height) {
      TraceLog(LOG_WARNING, "ATLAS: frame '%s' lies outside the %dx%d atlas",
               d.name, texture.width, texture.height);
    }
  }

  return true;
}
