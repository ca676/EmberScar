// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Item definitions and the read-only item table.
// Every gameplay system looks items up by string id through
// ItemDatabase::Get().GetDef(); unknown ids resolve to a harmless empty
// definition rather than crashing.

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "core/compiler.h"
#include "core/flat_map.h"

enum class ItemCategory {
  Weapon,
  Ammo,
  Armor,
  Helmet,
  Medkit,
  Bandage,
  Splint,
  Painkiller,
  Food,
  Grenade,
  Valuable
};

struct ItemDef {
  std::string id;
  std::string name;
  ItemCategory category;
  std::string spriteId;
  int value;
  int damage = 25;
  int maxAmmo = 30;
  float fireRate = 0.12f;
  float reloadTime = 2.0f;
  float armorValue = 0.0f;
  float castTime = 2.0f;

  float spreadBase = 0.9f;
  float spreadIncrement = 1.1f;
  float recoilKick = 1.4f;
  float armorPenetration = 0.0f;
};

class ItemDatabase {
public:
  static ItemDatabase &Get() {
    static ItemDatabase db;
    return db;
  }

  const ItemDef &GetDef(std::string_view id) const {
    const ItemDef *d = database.Find(id);
    if (d != nullptr)
      return *d;

    const ItemDef *empty = database.Find("");
    static const ItemDef fallback = {};
    return (empty != nullptr) ? *empty : fallback;
  }

private:
  // Populates the static item table. Defined in item_db.cpp.
  COLD NOINLINE ItemDatabase();

  FlatMap<ItemDef> database;
};

struct ItemStack {
  std::string itemId;
  int count = 1;
  int currentAmmo = 30;
};

struct PlayerLoadout {
  ItemStack primaryWeapon = {"ak47", 1, 30};
  ItemStack helmet = {"helmet_t3", 1, 0};
  ItemStack armor = {"armor_t3", 1, 0};
  std::vector<ItemStack> backpack = {{"medkit", 2, 0},
                                     {"bandage", 3, 0},
                                     {"splint", 2, 0},
                                     {"painkiller", 2, 0},
                                     {"ammo_545", 90, 0}};
};
