// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// xorshift128 pseudo-random generator.
// NOT cryptographically secure and deliberately so: gameplay only needs
// cheap, reproducible-from-a-seed numbers.

#pragma once

#include "core/compiler.h"
#include <cstdint>
#include <ctime>

class Random {
public:
  static Random &Get() {
    static Random instance;
    return instance;
  }
  float Float(float min = 0.0f, float max = 1.0f) {

    return min + (max - min) * ((Next() >> 8) * (1.0f / 16777216.0f));
  }
  int Int(int min, int max) {
    if (max <= min)
      return min;

    return min + (int)(Next() % (uint32_t)(max - min + 1));
  }

  void Seed(unsigned int seed) {

    s[0] = Mix(seed + 0x9E3779B9u);
    s[1] = Mix(seed + 0x85EBCA6Bu);
    s[2] = Mix(seed + 0xC2B2AE35u);
    s[3] = Mix(seed + 0x27D4EB2Fu);
    if ((s[0] | s[1] | s[2] | s[3]) == 0u)
      s[0] = 1u;
  }
  void Reseed() {
    Seed((unsigned int)time(nullptr) ^ (counter += 0x9E3779B9u));
  }

private:
  Random() { Reseed(); }
  FORCEINLINE static uint32_t Mix(uint32_t z) {
    z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
    z = (z ^ (z >> 13)) * 0xC2B2AE35u;
    return z ^ (z >> 16);
  }
  FORCEINLINE uint32_t Next() {
    uint32_t t = s[3];
    const uint32_t v = s[0];
    s[3] = s[2];
    s[2] = s[1];
    s[1] = v;
    t ^= t << 11;
    t ^= t >> 8;
    return s[0] = t ^ v ^ (v >> 19);
  }
  uint32_t s[4];
  uint32_t counter = 0;
};
#define RANDOM Random::Get()
