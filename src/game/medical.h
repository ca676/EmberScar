// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Per-limb health model: bleeding, fractures, painkillers, hydration and
// energy. Damage is always applied to a specific limb; death is decided by
// the head and thorax only.

#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "core/constants.h"
#include "core/random.h"

enum class BodyLimb {
  Head,
  Thorax,
  Stomach,
  LeftArm,
  RightArm,
  LeftLeg,
  RightLeg,
  COUNT
};

struct LimbState {
  std::string name;
  float hp;
  float maxHp;
  bool isBleeding = false;
  bool isFractured = false;
};

inline BodyLimb LimbFromRelativeY(float relY) {
  relY = std::clamp(relY, -1.0f, 1.0f);
  if (relY < -0.6f)
    return BodyLimb::Head;
  if (relY < 0.15f) {
    float r = RANDOM.Float();
    if (r < 0.42f)
      return BodyLimb::Thorax;
    if (r < 0.67f)
      return BodyLimb::Stomach;
    if (r < 0.835f)
      return BodyLimb::LeftArm;
    return BodyLimb::RightArm;
  }
  return (RANDOM.Float() < 0.5f) ? BodyLimb::LeftLeg : BodyLimb::RightLeg;
}

struct PlayerMedical {
  std::array<LimbState, static_cast<size_t>(BodyLimb::COUNT)> limbs;
  float hydration = 100.0f;
  float energy = 100.0f;
  float painTimer = 0.0f;
  float painkillerTimer = 0.0f;

  PlayerMedical() { Reset(); }

  NOINLINE void Reset() {
    limbs[static_cast<size_t>(BodyLimb::Head)] = {"HEAD", 35.0f, 35.0f, false,
                                                  false};
    limbs[static_cast<size_t>(BodyLimb::Thorax)] = {"CHEST", 85.0f, 85.0f,
                                                    false, false};
    limbs[static_cast<size_t>(BodyLimb::Stomach)] = {"STOMACH", 70.0f, 70.0f,
                                                     false, false};
    limbs[static_cast<size_t>(BodyLimb::LeftArm)] = {"L.ARM", 60.0f, 60.0f,
                                                     false, false};
    limbs[static_cast<size_t>(BodyLimb::RightArm)] = {"R.ARM", 60.0f, 60.0f,
                                                      false, false};
    limbs[static_cast<size_t>(BodyLimb::LeftLeg)] = {"L.LEG", 65.0f, 65.0f,
                                                     false, false};
    limbs[static_cast<size_t>(BodyLimb::RightLeg)] = {"R.LEG", 65.0f, 65.0f,
                                                      false, false};
    hydration = 100.0f;
    energy = 100.0f;
    painTimer = 0.0f;
    painkillerTimer = 0.0f;
  }

  float GetTotalHp() const {
    float sum = 0.0f;
    for (const auto &l : limbs)
      sum += l.hp;
    return sum;
  }
  float GetMaxTotalHp() const {
    float sum = 0.0f;
    for (const auto &l : limbs)
      sum += l.maxHp;
    return sum;
  }

  bool HasBleeding() const {
    for (const auto &l : limbs)
      if (l.isBleeding)
        return true;
    return false;
  }
  bool HasFracture() const {
    for (const auto &l : limbs)
      if (l.isFractured)
        return true;
    return false;
  }
  bool HasLegFracture() const {
    return limbs[static_cast<size_t>(BodyLimb::LeftLeg)].isFractured ||
           limbs[static_cast<size_t>(BodyLimb::RightLeg)].isFractured;
  }

  bool tookDamageThisFrame = false;

  void ApplyDamage(float damage, BodyLimb targetLimb) {
    tookDamageThisFrame = true;
    LimbState &limb = limbs[static_cast<size_t>(targetLimb)];

    float dmg = damage;
    if (targetLimb == BodyLimb::Head)
      dmg *= Constants::HEADSHOT_DAMAGE_MULT;
    limb.hp -= dmg;
    if (limb.hp <= 0.0f) {
      limb.hp = 0.0f;
      limb.isFractured = true;
    }
    if (RANDOM.Float() < Constants::BLEED_CHANCE)
      limb.isBleeding = true;
    painTimer = Constants::PAIN_FLASH_DURATION;
  }

  void ApplyDamage(float damage) {
    float r = RANDOM.Float();
    BodyLimb limb;
    if (r < 0.5f)
      limb = BodyLimb::Thorax;
    else if (r < 0.75f)
      limb = BodyLimb::Stomach;
    else if (r < 0.85f)
      limb = BodyLimb::LeftArm;
    else if (r < 0.95f)
      limb = BodyLimb::RightArm;
    else
      limb = (RANDOM.Float() < 0.5f) ? BodyLimb::LeftLeg : BodyLimb::RightLeg;
    ApplyDamage(damage, limb);
  }

  void Update(float dt) {
    for (auto &l : limbs) {
      if (l.isBleeding) {
        l.hp -= Constants::BLEED_DPS * dt;
        if (l.hp <= 0.0f) {
          l.hp = 0.0f;
          l.isFractured = true;
        }
      }
    }
    float hydDecay = Constants::HYDRATION_DECAY_PER_SEC;
    if (limbs[static_cast<size_t>(BodyLimb::Stomach)].hp <= 0.0f)
      hydDecay *= Constants::STOMACH_INJURY_THIRST_MULT;
    hydration = std::max(0.0f, hydration - hydDecay * dt);
    energy = std::max(0.0f, energy - Constants::ENERGY_DECAY_PER_SEC * dt);

    if (hydration <= 0.0f) {
      LimbState &stomach = limbs[static_cast<size_t>(BodyLimb::Stomach)];
      stomach.hp = std::max(0.0f, stomach.hp - 0.5f * dt);
    }

    if (painkillerTimer > 0.0f)
      painkillerTimer -= dt;
    if (painTimer > 0.0f)
      painTimer -= dt;
  }

  bool HasLowStats() const {
    return hydration <= Constants::LOW_STAT_THRESHOLD ||
           energy <= Constants::LOW_STAT_THRESHOLD;
  }
};
