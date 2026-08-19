// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Gameplay tuning values. Everything here is balance data, not engine
// configuration -- change freely when tuning the feel of the game.

#pragma once

namespace Constants {
constexpr int SCREEN_WIDTH = 1024;
constexpr int SCREEN_HEIGHT = 720;

constexpr float MAP_WIDTH = 3200.0f;
constexpr float MAP_HEIGHT = 1000.0f;
constexpr float GROUND_Y = MAP_HEIGHT - 60.0f;

constexpr float GRAVITY = 950.0f;
constexpr float MAX_FALL_SPEED = 850.0f;
constexpr float PLAYER_RADIUS = 18.0f;
constexpr float WALK_SPEED = 220.0f;
constexpr float RUN_SPEED = 360.0f;
constexpr float JUMP_FORCE = -520.0f;

constexpr float BULLET_SPEED = 950.0f;
constexpr float BULLET_LIFETIME = 2.0f;

constexpr float ENEMY_RADIUS = 18.0f;
constexpr float ENEMY_SPEED = 100.0f;
constexpr float ENEMY_VIEW_RANGE = 550.0f;
constexpr float ENEMY_SHOOT_RANGE = 450.0f;

constexpr float EXTRACT_TIME = 5.0f;
constexpr float EXTRACT_RADIUS = 65.0f;

constexpr float MELEE_HIT_COOLDOWN = 1.5f;
constexpr float MELEE_HIT_RANGE_PAD = 5.0f;
constexpr float ENEMY_BULLET_LIFETIME = 1.8f;
constexpr float ARMOR_DAMAGE_REDUCTION = 0.25f;
constexpr float MIN_BULLET_DAMAGE = 6.0f;
constexpr float BLEED_DPS = 1.2f;
constexpr float BLEED_CHANCE = 0.35f;
constexpr float PAIN_FLASH_DURATION = 10.0f;

constexpr float VISUAL_HALF_HEIGHT = 42.0f;
constexpr float HEADSHOT_DAMAGE_MULT = 3.0f;

constexpr float HYDRATION_DECAY_PER_SEC = 0.4f;
constexpr float STOMACH_INJURY_THIRST_MULT = 3.0f;
constexpr float ENERGY_DECAY_PER_SEC = 0.3f;
constexpr float LOW_STAT_THRESHOLD = 15.0f;
constexpr float LOW_STAT_SPEED_MULT = 0.8f;

constexpr float MEDKIT_HEAL_AMOUNT = 40.0f;
constexpr float PAINKILLER_DURATION = 45.0f;

constexpr float LEG_FRACTURE_SPEED_MULT = 0.45f;
constexpr float ENEMY_PATROL_SPEED_MULT = 0.5f;
constexpr float ENEMY_PATROL_HALF_RANGE = 120.0f;
constexpr float CAMERA_SMOOTH_FACTOR = 0.12f;

constexpr float LOOT_INTERACT_RADIUS = 60.0f;
constexpr float BULLET_SPAWN_OFFSET = 20.0f;
constexpr float MUZZLE_FLASH_OFFSET = 25.0f;
} // namespace Constants
