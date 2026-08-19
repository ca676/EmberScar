// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Sound synthesis, the streaming mixer callback and voice management.
// Drop a background_ambient_lossless.hpp next to the sources to get an
// embedded ambient track; without it the game simply runs silent ambience.

#include "audio/audio.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "core/constants.h"
#include "core/random.h"

#if defined(__has_include)
#if __has_include("background_ambient_lossless.hpp")
#include "background_ambient_lossless.hpp"
#define EP2D_HAS_EMBEDDED_AMBIENT 1
#endif
#endif

namespace Audio {

static int BasePriority(SfxId id) {
  switch (id) {
  case SFX_EXPLOSION:
  case SFX_EXPLOSION_WARN:
    return 6;
  case SFX_GUN_PLAYER:
  case SFX_GUN_ENEMY:
  case SFX_FLASH:
    return 5;
  case SFX_HIT:
    return 4;
  case SFX_LOOT:
  case SFX_LOOT_RARE:
    return 3;
  case SFX_FOOTSTEP:
  case SFX_FOOTSTEP_SOFT:
    return 2;
  case SFX_INTERACT:
  case SFX_SMOKE:
    return 1;
  default:
    return 0;
  }
}

static float BaseVolume(SfxId id) {
  switch (id) {
  case SFX_GUN_PLAYER:
    return 0.60f;
  case SFX_GUN_ENEMY:
    return 0.50f;
  case SFX_HIT:
    return 0.35f;
  case SFX_LOOT:
    return 0.28f;
  case SFX_LOOT_RARE:
    return 0.31f;
  case SFX_FOOTSTEP:
    return 0.15f;
  case SFX_FOOTSTEP_SOFT:
    return 0.15f;
  case SFX_EXPLOSION:
    return 0.75f;
  case SFX_EXPLOSION_WARN:
    return 0.25f;
  case SFX_FLASH:
    return 0.50f;
  case SFX_SMOKE:
    return 0.22f;
  case SFX_INTERACT:
    return 0.20f;
  case SFX_UI:
    return 0.18f;
  default:
    return 0.2f;
  }
}

struct NoiseGen {
  unsigned int s;
  explicit NoiseGen(unsigned int seed) : s(seed ? seed : 0x9E3779B9u) {}
  float operator()() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return ((float)(s & 0xFFFFFF) / 8388607.5f) - 1.0f;
  }
};

static inline float LowPassAlpha(float cutoffHz) {
  float a = 1.0f - std::exp(-2.0f * PI * cutoffHz / (float)SYNTH_RATE);
  return std::min(1.0f, std::max(0.0f, a));
}

static void ApplyLowPass(std::vector<float> &buf, float cutoffHz, int poles) {
  float a = LowPassAlpha(cutoffHz);
  for (int p = 0; p < poles; ++p) {
    float y = 0.0f;
    for (auto &x : buf) {
      y += a * (x - y);
      x = y;
    }
  }
}

static void ApplyHighPass(std::vector<float> &buf, float cutoffHz) {
  float a = LowPassAlpha(cutoffHz);
  float y = 0.0f;
  for (auto &x : buf) {
    y += a * (x - y);
    x = x - y;
  }
}

static inline float AdEnvelope(float t, float attack, float decay) {
  if (attack < 0.002f)
    attack = 0.002f;
  if (t < 0.0f)
    return 0.0f;
  if (t < attack)
    return t / attack;
  return std::exp(-(t - attack) / std::max(0.001f, decay) * 3.0f);
}

static void Normalize(std::vector<float> &buf, float peak = 0.95f) {
  float mx = 0.0f;
  for (float v : buf)
    mx = std::max(mx, std::fabs(v));
  if (mx < 1e-6f)
    return;
  float k = peak / mx;
  for (auto &v : buf)
    v *= k;
}

static void TailFade(std::vector<float> &buf, float seconds = 0.004f) {
  int n = (int)(seconds * SYNTH_RATE);
  int total = (int)buf.size();
  if (n <= 0 || n >= total)
    return;
  for (int i = 0; i < n; ++i)
    buf[total - n + i] *= 1.0f - (float)i / (float)n;
}

static Wave WaveFrom(const std::vector<float> &buf) {
  Wave w{};
  w.frameCount = (unsigned int)buf.size();
  w.sampleRate = (unsigned int)SYNTH_RATE;
  w.sampleSize = 16;
  w.channels = 1;

  short *pcm = (short *)std::malloc(buf.size() * sizeof(short));
  if (pcm == nullptr) {
    w.frameCount = 0;
    return w;
  }
  for (size_t i = 0; i < buf.size(); ++i) {
    float v = std::min(1.0f, std::max(-1.0f, buf[i]));
    pcm[i] = (short)(v * 32767.0f);
  }
  w.data = pcm;
  return w;
}

static std::vector<float> SynthGunPlayer(float attackOffset = 0.0f) {
  const float dur = 0.10f;
  int n = (int)(dur * SYNTH_RATE);
  std::vector<float> noise(n);
  NoiseGen rng(0xA51C0DE1u);
  for (int i = 0; i < n; ++i)
    noise[i] = rng();

  ApplyLowPass(noise, 1500.0f, 2);

  std::vector<float> out(n);
  for (int i = 0; i < n; ++i) {
    float t = (float)i / SYNTH_RATE;
    float env = AdEnvelope(t, 0.005f + attackOffset, 0.04f);
    float sine = std::sin(2.0f * PI * 80.0f * t);

    float square = std::tanh(sine * 3.0f);
    out[i] = env * (noise[i] * 0.55f + sine * 0.6f + square * 0.25f);
  }
  ApplyLowPass(out, 4000.0f, 1);
  Normalize(out);
  TailFade(out);
  return out;
}

static std::vector<float> SynthGunEnemy() {
  const float dur = 0.15f;
  int n = (int)(dur * SYNTH_RATE);
  std::vector<float> noise(n);
  NoiseGen rng(0xB2E4F00Du);
  for (int i = 0; i < n; ++i)
    noise[i] = rng();
  ApplyLowPass(noise, 900.0f, 2);

  std::vector<float> out(n);
  for (int i = 0; i < n; ++i) {
    float t = (float)i / SYNTH_RATE;
    float env = AdEnvelope(t, 0.010f, 0.06f);
    out[i] = env * (noise[i] * 0.6f + std::sin(2.0f * PI * 75.0f * t) * 0.55f);
  }
  ApplyLowPass(out, 1500.0f, 1);
  Normalize(out);
  TailFade(out);
  return out;
}

static std::vector<float> SynthHit() {
  const float dur = 0.05f;
  int n = (int)(dur * SYNTH_RATE);
  std::vector<float> out(n);
  for (int i = 0; i < n; ++i) {
    float t = (float)i / SYNTH_RATE;
    float env = AdEnvelope(t, 0.002f, 0.03f);

    float f = 150.0f - 40.0f * (t / dur);
    out[i] = env * std::sin(2.0f * PI * f * t);
  }
  ApplyLowPass(out, 900.0f, 1);
  Normalize(out);
  TailFade(out);
  return out;
}

static std::vector<float> SynthLoot(float baseHz) {
  const float dur = 0.15f;
  int n = (int)(dur * SYNTH_RATE);
  std::vector<float> out(n);
  float phase = 0.0f;
  for (int i = 0; i < n; ++i) {
    float t = (float)i / SYNTH_RATE;
    float env = AdEnvelope(t, 0.01f, 0.12f);
    float f = baseHz + 500.0f * (t / dur);
    phase += 2.0f * PI * f / SYNTH_RATE;
    out[i] = env * (std::sin(phase) * 0.8f + std::sin(phase * 2.0f) * 0.15f);
  }
  ApplyLowPass(out, 3500.0f, 1);
  Normalize(out);
  TailFade(out);
  return out;
}

static std::vector<float> SynthFootstep(float lowBoost) {
  const float dur = 0.035f;
  int n = (int)(dur * SYNTH_RATE);
  std::vector<float> noise(n);
  NoiseGen rng(0xC0FFEE11u);
  for (int i = 0; i < n; ++i)
    noise[i] = rng();
  ApplyLowPass(noise, 700.0f, 2);

  std::vector<float> out(n);
  for (int i = 0; i < n; ++i) {
    float t = (float)i / SYNTH_RATE;
    float env = AdEnvelope(t, 0.002f, 0.025f);
    out[i] = env * (noise[i] * 0.7f +
                    std::sin(2.0f * PI * 60.0f * t) * 0.45f * lowBoost);
  }
  ApplyLowPass(out, 1200.0f, 1);
  Normalize(out);
  TailFade(out);
  return out;
}

static std::vector<float> SynthExplosion() {
  const float dur = 0.40f;
  int n = (int)(dur * SYNTH_RATE);
  std::vector<float> noise(n);
  NoiseGen rng(0xDEADBE71u);
  for (int i = 0; i < n; ++i)
    noise[i] = rng();
  ApplyLowPass(noise, 800.0f, 2);

  std::vector<float> out(n);
  float phase = 0.0f;
  for (int i = 0; i < n; ++i) {
    float t = (float)i / SYNTH_RATE;
    float env = AdEnvelope(t, 0.005f, 0.25f);

    float f = 55.0f - 20.0f * (t / dur);
    phase += 2.0f * PI * f / SYNTH_RATE;
    out[i] = env * (noise[i] * 0.5f + std::sin(phase) * 0.85f);
  }
  ApplyLowPass(out, 2500.0f, 1);
  Normalize(out);
  TailFade(out, 0.02f);
  return out;
}

static std::vector<float> SynthExplosionWarn() {
  const float dur = 0.03f;
  int n = (int)(dur * SYNTH_RATE);
  std::vector<float> out(n);
  NoiseGen rng(0x1337BEEFu);
  for (int i = 0; i < n; ++i)
    out[i] = rng();

  ApplyHighPass(out, 700.0f);
  ApplyLowPass(out, 1500.0f, 3);
  for (int i = 0; i < n; ++i) {
    float t = (float)i / SYNTH_RATE;
    out[i] *= AdEnvelope(t, 0.002f, 0.012f);
  }
  Normalize(out, 0.8f);
  TailFade(out);
  return out;
}

static std::vector<float> SynthFlash() {
  const float dur = 0.20f;
  int n = (int)(dur * SYNTH_RATE);
  std::vector<float> out(n);
  NoiseGen rng(0x5EEDF1A5u);
  for (int i = 0; i < n; ++i)
    out[i] = rng();

  ApplyHighPass(out, 600.0f);
  ApplyLowPass(out, 1500.0f, 3);
  for (int i = 0; i < n; ++i) {
    float t = (float)i / SYNTH_RATE;
    out[i] *= AdEnvelope(t, 0.002f, 0.15f);
  }
  Normalize(out);
  TailFade(out);
  return out;
}

static std::vector<float> SynthSmoke() {
  const float dur = 3.0f;
  int n = (int)(dur * SYNTH_RATE);
  std::vector<float> out(n);
  NoiseGen rng(0x7A5C0DE9u);
  for (int i = 0; i < n; ++i)
    out[i] = rng();
  ApplyLowPass(out, 2000.0f, 2);
  const float attack = 0.05f, release = 0.30f;
  for (int i = 0; i < n; ++i) {
    float t = (float)i / SYNTH_RATE;
    float env = 1.0f;
    if (t < attack)
      env = t / attack;
    else if (t > dur - release)
      env = (dur - t) / release;
    out[i] *= env;
  }
  Normalize(out);
  return out;
}

static std::vector<float> SynthInteract() {
  const float dur = 0.08f;
  int n = (int)(dur * SYNTH_RATE);
  std::vector<float> out(n);
  for (int i = 0; i < n; ++i) {
    float t = (float)i / SYNTH_RATE;
    float env = AdEnvelope(t, 0.003f, 0.06f);

    float ph = std::fmod(440.0f * t, 1.0f);
    float tri = 4.0f * std::fabs(ph - 0.5f) - 1.0f;
    out[i] = env * tri;
  }
  ApplyLowPass(out, 2200.0f, 2);
  Normalize(out);
  TailFade(out);
  return out;
}

static std::vector<float> SynthUi() {
  const float dur = 0.06f;
  int n = (int)(dur * SYNTH_RATE);
  std::vector<float> out(n);
  float phase = 0.0f;
  for (int i = 0; i < n; ++i) {
    float t = (float)i / SYNTH_RATE;
    float env = AdEnvelope(t, 0.003f, 0.04f);
    float f = 620.0f + 320.0f * (t / dur);
    phase += 2.0f * PI * f / SYNTH_RATE;
    out[i] = env * std::sin(phase);
  }
  ApplyLowPass(out, 2600.0f, 1);
  Normalize(out, 0.85f);
  TailFade(out);
  return out;
}

static std::atomic<float> g_eqTargetAlpha{1.0f};
static std::atomic<float> g_eqTargetGain{1.0f};
static std::atomic<float> g_muteTarget{1.0f};
static std::atomic<bool> g_processorOn{false};

constexpr float EQ_STEP = 1.0f / (0.30f * 44100.0f);
constexpr float MUTE_STEP = 1.0f / (0.05f * 44100.0f);

constexpr float PEAK_CEILING = 0.88f;

static void MixedProcessor(void *bufferData, unsigned int frames) {
  float *d = (float *)bufferData;
  if (d == nullptr)
    return;

  static float lpL = 0.0f, lpR = 0.0f;
  static float curAlpha = 1.0f, curGain = 1.0f, curMute = 1.0f;

  const float tgtAlpha = g_eqTargetAlpha.load(std::memory_order_relaxed);
  const float tgtGain = g_eqTargetGain.load(std::memory_order_relaxed);
  const float tgtMute = g_muteTarget.load(std::memory_order_relaxed);

  for (unsigned int i = 0; i < frames; ++i) {

    if (curAlpha < tgtAlpha)
      curAlpha = std::min(tgtAlpha, curAlpha + EQ_STEP);
    else
      curAlpha = std::max(tgtAlpha, curAlpha - EQ_STEP);
    if (curGain < tgtGain)
      curGain = std::min(tgtGain, curGain + EQ_STEP);
    else
      curGain = std::max(tgtGain, curGain - EQ_STEP);
    if (curMute < tgtMute)
      curMute = std::min(tgtMute, curMute + MUTE_STEP);
    else
      curMute = std::max(tgtMute, curMute - MUTE_STEP);

    float l = d[i * 2 + 0];
    float r = d[i * 2 + 1];
    lpL += curAlpha * (l - lpL);
    lpR += curAlpha * (r - lpR);
    float outL = lpL * curGain * curMute;
    float outR = lpR * curGain * curMute;

    if (outL > PEAK_CEILING || outL < -PEAK_CEILING)
      outL = PEAK_CEILING * std::tanh(outL / PEAK_CEILING);
    if (outR > PEAK_CEILING || outR < -PEAK_CEILING)
      outR = PEAK_CEILING * std::tanh(outR / PEAK_CEILING);

    d[i * 2 + 0] = outL;
    d[i * 2 + 1] = outR;
  }
}

AcousticSpace ClassifyZone(const char *zoneName) {
  if (zoneName == nullptr)
    return SPACE_OPEN;
  std::string n(zoneName);
  for (auto &c : n)
    c = (char)std::toupper((unsigned char)c);
  auto has = [&](const char *k) { return n.find(k) != std::string::npos; };

  if (has("DECK") || has("CORRIDOR") || has("TUNNEL") || has("ALLEY") ||
      has("PIPE") || has("CATWALK") || has("WALKWAY") || has("PASS"))
    return SPACE_NARROW;
  if (has("BLOCK") || has("CONTROL") || has("UNIT") || has("HALL") ||
      has("BUNKER") || has("INTERIOR") || has("WAREHOUSE") || has("CRUSHER"))
    return SPACE_INDOOR;
  return SPACE_OPEN;
}

void Manager::Init() {
  InitAudioDevice();
  if (!IsAudioDeviceReady()) {

    return;
  }

  BuildAllSfx();
  LoadAmbient();

  AttachAudioMixedProcessor(MixedProcessor);
  g_processorOn.store(true);
  ready = true;

  if (IsSoundValid(voices[SFX_UI][0])) {
    SetSoundVolume(voices[SFX_UI][0], 0.0f);
    PlaySound(voices[SFX_UI][0]);
  }
  ApplySpace(SPACE_OPEN, true);
}

void Manager::Shutdown() {
  if (g_processorOn.exchange(false))
    DetachAudioMixedProcessor(MixedProcessor);
  for (int s = 0; s < SFX_COUNT; ++s) {

    for (size_t v = 1; v < voices[s].size(); ++v)
      if (IsSoundValid(voices[s][v]))
        UnloadSoundAlias(voices[s][v]);
    if (!voices[s].empty() && IsSoundValid(voices[s][0]))
      UnloadSound(voices[s][0]);
    voices[s].clear();
  }
  if (ambientLoaded) {
    UnloadMusicStream(ambient);
    ambientLoaded = false;
  }
  if (IsAudioDeviceReady())
    CloseAudioDevice();
  ready = false;
}

void Manager::Update(float dt) {
  if (!ready)
    return;
  if (ambientLoaded && !muted) {
    UpdateMusicStream(ambient);

    if (ambientFade < 1.0f) {
      ambientFade = std::min(1.0f, ambientFade + dt / 0.5f);
      SetMusicVolume(ambient, VOL_AMBIENT * masterVolume * ambientFade);
    }
  }

  if (lastSfxTimer > 0.0f) {
    lastSfxTimer -= dt;
    if (lastSfxTimer <= 0.0f) {
      lastSfx = -1;
      repeatCount = 0;
    }
  }
}

void Manager::SetMuted(bool m) {
  muted = m;
  g_muteTarget.store(m ? 0.0f : 1.0f, std::memory_order_relaxed);
  if (!ready || !ambientLoaded)
    return;
  if (m)
    PauseMusicStream(ambient);
  else
    ResumeMusicStream(ambient);
}

void Manager::ToggleMute() { SetMuted(!muted); }

void Manager::ApplySpace(AcousticSpace sp, bool immediate) {
  float alpha, gain;
  switch (sp) {
  case SPACE_NARROW:

    alpha = 1.0f;
    gain = 0.94f;
    break;
  case SPACE_INDOOR:

    alpha = LowPassAlpha(5200.0f);
    gain = 1.08f;
    break;
  case SPACE_OPEN:
  default:

    alpha = LowPassAlpha(3200.0f);
    gain = 1.0f;
    break;
  }
  g_eqTargetAlpha.store(alpha, std::memory_order_relaxed);
  g_eqTargetGain.store(gain, std::memory_order_relaxed);
  (void)immediate;
}

void Manager::Play(SfxId id, const PlayParams &p) {
  if (!ready || muted || id < 0 || id >= SFX_COUNT || voices[id].empty())
    return;

  float volume = BaseVolume(id) * masterVolume;
  float pan = 0.5f;
  float dist = 0.0f;
  if (p.positional) {
    dist = std::fabs(p.worldX - p.listenerX);
    if (dist >= MAX_HEAR_DIST)
      return;
    volume *= (1.0f - dist / MAX_HEAR_DIST);

    if ((id == SFX_GUN_ENEMY || id == SFX_GUN_PLAYER) && dist > 800.0f)
      volume = std::min(volume, BaseVolume(id) * masterVolume * 0.30f);

    float rel = (p.worldX - p.listenerX) / MAX_HEAR_DIST;
    pan = 0.5f + std::min(0.45f, std::max(-0.45f, rel * 0.9f));
  }
  if (volume <= 0.001f)
    return;

  int priority = BasePriority(id);
  if (p.positional && dist < 200.0f)
    priority += 2;
  if (p.behindPlayer)
    priority += 1;
  if (p.approaching)
    priority += 1;

  float pitch = 1.0f;
  if (lastSfx == (int)id) {
    repeatCount++;
  } else {
    lastSfx = (int)id;
    repeatCount = 1;
  }
  lastSfxTimer = 2.0f;
  if (repeatCount > 5) {

    pitch = 1.0f + RANDOM.Float(-0.037f, 0.037f);
    volume *= 1.0f + RANDOM.Float(-0.03f, 0.03f);
  }

  Sound *slot = AcquireVoice(id, priority, volume);
  if (slot == nullptr)
    return;

  SetSoundVolume(*slot, volume);
  SetSoundPitch(*slot, pitch);
  SetSoundPan(*slot, p.positional ? pan : 0.5f);
  PlaySound(*slot);
}

void Manager::PlayExplosionWarning(float worldX, float listenerX) {
  PlayParams p;
  p.worldX = worldX;
  p.listenerX = listenerX;
  p.positional = true;
  Play(SFX_EXPLOSION_WARN, p);
}

void Manager::AddSfx(SfxId id, const std::vector<float> &samples,
                     int aliasCount) {
  Wave w = WaveFrom(samples);
  if (!IsWaveValid(w)) {

    return;
  }
  Sound base = LoadSoundFromWave(w);
  UnloadWave(w);
  if (!IsSoundValid(base)) {

    return;
  }
  voices[id].push_back(base);
  for (int i = 1; i < aliasCount; ++i) {
    Sound a = LoadSoundAlias(base);
    if (IsSoundValid(a))
      voices[id].push_back(a);
  }
}

void Manager::BuildAllSfx() {

  AddSfx(SFX_GUN_PLAYER, SynthGunPlayer(0.0f), 1);
  AddSfx(SFX_GUN_ENEMY, SynthGunEnemy(), 3);
  AddSfx(SFX_HIT, SynthHit(), 2);
  AddSfx(SFX_LOOT, SynthLoot(400.0f), 2);
  AddSfx(SFX_LOOT_RARE, SynthLoot(450.0f), 1);
  AddSfx(SFX_FOOTSTEP, SynthFootstep(1.0f), 2);
  AddSfx(SFX_FOOTSTEP_SOFT, SynthFootstep(1.2f), 2);
  AddSfx(SFX_EXPLOSION, SynthExplosion(), 2);
  AddSfx(SFX_EXPLOSION_WARN, SynthExplosionWarn(), 2);
  AddSfx(SFX_FLASH, SynthFlash(), 1);
  AddSfx(SFX_SMOKE, SynthSmoke(), 1);
  AddSfx(SFX_INTERACT, SynthInteract(), 2);
  AddSfx(SFX_UI, SynthUi(), 2);
}

Sound *Manager::AcquireVoice(SfxId id, int priority, float volume) {

  int n = (int)voices[id].size();
  if (n == 0)
    return nullptr;
  for (int i = 0; i < n && i < 4; ++i) {
    if (!IsSoundPlaying(voices[id][i])) {

      if (!MakeRoom(priority, volume))
        return nullptr;
      voiceInfo[id][i] = {priority, volume};
      return &voices[id][i];
    }
  }

  int weakest = 0;
  for (int i = 1; i < n && i < 4; ++i)
    if (voiceInfo[id][i].volume < voiceInfo[id][weakest].volume)
      weakest = i;
  if (volume <= voiceInfo[id][weakest].volume && n > 1)
    return nullptr;
  StopSound(voices[id][weakest]);
  voiceInfo[id][weakest] = {priority, volume};
  return &voices[id][weakest];
}

bool Manager::MakeRoom(int priority, float volume) {
  int active = 0;
  int worstS = -1, worstV = -1;
  int worstPrio = 999;
  float worstVol = 1e9f;
  for (int s = 0; s < SFX_COUNT; ++s) {
    for (int v = 0; v < (int)voices[s].size() && v < 4; ++v) {
      if (!IsSoundPlaying(voices[s][v]))
        continue;
      active++;
      const VoiceInfo &vi = voiceInfo[s][v];
      if (vi.priority < worstPrio ||
          (vi.priority == worstPrio && vi.volume < worstVol)) {
        worstPrio = vi.priority;
        worstVol = vi.volume;
        worstS = s;
        worstV = v;
      }
    }
  }
  if (active < MAX_VOICES)
    return true;
  if (worstS < 0)
    return false;

  if (priority > worstPrio || (priority == worstPrio && volume > worstVol)) {
    StopSound(voices[worstS][worstV]);
    voiceInfo[worstS][worstV] = {-1, 0.0f};
    return true;
  }
  return false;
}

void Manager::LoadAmbient() {
#ifdef EP2D_HAS_EMBEDDED_AMBIENT

  using namespace LosslessAudio_background_ambient;
  const unsigned char *data = AUDIO_DATA;
  int size = (int)AUDIO_SIZE;

  const char *type = ".wav";
  if (size > 4) {
    if (data[0] == 'O' && data[1] == 'g' && data[2] == 'g')
      type = ".ogg";
    else if (data[0] == 'q' && data[1] == 'o' && data[2] == 'a')
      type = ".qoa";
    else if (data[0] == 'I' && data[1] == 'D' && data[2] == '3')
      type = ".mp3";
    else if (data[0] == 0xFF && (data[1] & 0xE0) == 0xE0)
      type = ".mp3";
  }
  ambient = LoadMusicStreamFromMemory(type, data, size);
#else
  const char *candidates[] = {"ambient.ogg", "ambient.wav", "ambient.qoa",
                              "ambient.mp3"};
  for (const char *c : candidates) {
    if (!FileExists(c))
      continue;
    ambient = LoadMusicStream(c);
    break;
  }
#endif
  if (!IsMusicValid(ambient)) {

    return;
  }
  ambient.looping = true;
  ambientLoaded = true;
  ambientFade = 0.0f;
  SetMusicVolume(ambient, 0.0f);
  PlayMusicStream(ambient);
}

void PlayUi() { g_audio.Play(SFX_UI); }
void PlayAt(SfxId id, float worldX, float listenerX, bool behind,
            bool approaching) {
  PlayParams p;
  p.worldX = worldX;
  p.listenerX = listenerX;
  p.positional = true;
  p.behindPlayer = behind;
  p.approaching = approaching;
  g_audio.Play(id, p);
}

} // namespace Audio
