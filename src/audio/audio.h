// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Procedural audio. Every sound effect is synthesised at start-up rather
// than shipped as a file, which keeps the repository free of audio assets.
// Playback is voice-limited and priority-based (see MakeRoom).

#pragma once

#include <vector>

#include "raylib.h"

namespace Audio {

constexpr int SYNTH_RATE = 22050;
constexpr int MAX_VOICES = 4;
constexpr float MAX_HEAR_DIST = 1000.0f;

constexpr float VOL_AMBIENT = 0.22f;

enum SfxId {
  SFX_GUN_PLAYER = 0,
  SFX_GUN_ENEMY,
  SFX_HIT,
  SFX_LOOT,
  SFX_LOOT_RARE,
  SFX_FOOTSTEP,
  SFX_FOOTSTEP_SOFT,
  SFX_EXPLOSION,
  SFX_EXPLOSION_WARN,
  SFX_FLASH,
  SFX_SMOKE,
  SFX_INTERACT,
  SFX_UI,
  SFX_COUNT
};

enum AcousticSpace { SPACE_OPEN = 0, SPACE_NARROW, SPACE_INDOOR };

// Maps a zone name to a reverb/EQ profile. Purely heuristic keyword matching,
// so a new zone name without a keyword simply sounds "outdoors".
AcousticSpace ClassifyZone(const char *zoneName);

struct PlayParams {
  float worldX = 0.0f;
  float listenerX = 0.0f;
  bool positional = false;
  bool behindPlayer = false;
  bool approaching = false;
};

class Manager {

public:
  bool ready = false;
  bool muted = false;
  float masterVolume = 1.0f;
  void Init();
  void Shutdown();
  void Update(float dt);
  void SetMuted(bool m);
  void ToggleMute();
  void ApplySpace(AcousticSpace sp, bool immediate = false);
  void Play(SfxId id, const PlayParams &p = PlayParams());
  void PlayExplosionWarning(float worldX, float listenerX);

private:
  std::vector<Sound> voices[SFX_COUNT];
  Music ambient{};
  bool ambientLoaded = false;
  float ambientFade = 0.0f;
  int lastSfx = -1;
  int repeatCount = 0;
  float lastSfxTimer = 0.0f;

  struct VoiceInfo {
    int priority = -1;
    float volume = 0.0f;
  };
  VoiceInfo voiceInfo[SFX_COUNT][4];
  void AddSfx(SfxId id, const std::vector<float> &samples, int aliasCount);
  void BuildAllSfx();
  Sound *AcquireVoice(SfxId id, int priority, float volume);
  bool MakeRoom(int priority, float volume);
  void LoadAmbient();
};

// The single audio device wrapper. Everything else in the game talks to sound
// through this object or the two convenience helpers below.
inline Manager g_audio;

// Non-positional UI blip.
void PlayUi();

// Positional one-shot: pans and attenuates by the distance between worldX and
// the listener, and darkens the tone for sources behind the player.
void PlayAt(SfxId id, float worldX, float listenerX, bool behind = false,
            bool approaching = false);

} // namespace Audio
