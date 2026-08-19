// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// The item table. Balance data only -- safe to edit without touching logic.

#include "game/item_db.h"

ItemDatabase::ItemDatabase() {

  database[""] = {"", "(Empty)", ItemCategory::Valuable, "", 0};

  database["ak47"] = {"ak47",       "AK-47 Rifle", ItemCategory::Weapon,
                      "sprite_143", 4500,          32,
                      30,           0.12f,         2.0f};
  database["pistol"] = {"pistol",     "M9 Pistol", ItemCategory::Weapon,
                        "sprite_144", 1200,        22,
                        15,           0.22f,       1.4f};
  database["shotgun"] = {"shotgun",
                         "M133 Shotgun",
                         ItemCategory::Weapon,
                         "sprite_145",
                         2800,
                         68,
                         8,
                         0.65f,
                         2.8f};
  database["smg"] = {"smg",
                     "MP5 Submachine Gun",
                     ItemCategory::Weapon,
                     "sprite_146",
                     3600,
                     24,
                     30,
                     0.08f,
                     1.6f};

  database["ammo_545"] = {"ammo_545", "5.45x39mm Ammo Box", ItemCategory::Ammo,
                          "sprite_12", 400};

  database["helmet_t3"] = {"helmet_t3",
                           "SH12 Helmet",
                           ItemCategory::Helmet,
                           "sprite_343",
                           2500,
                           0,
                           0,
                           0.0f,
                           0.0f,
                           30.0f};
  database["armor_t3"] = {"armor_t3",
                          "6B2 Body Armor",
                          ItemCategory::Armor,
                          "sprite_341",
                          5000,
                          0,
                          0,
                          0.0f,
                          0.0f,
                          50.0f};
  database["armor_t4"] = {"armor_t4",
                          "Heavy Tactical Vest",
                          ItemCategory::Armor,
                          "sprite_342",
                          12000,
                          0,
                          0,
                          0.0f,
                          0.0f,
                          80.0f};

  database["grenade"] = {"grenade",
                         "Frag Grenade",
                         ItemCategory::Grenade,
                         "sprite_55",
                         600,
                         95,
                         0,
                         0.0f,
                         0.0f,
                         0.0f,
                         0.6f};

  database["medkit"] = {"medkit",
                        "Military Medkit",
                        ItemCategory::Medkit,
                        "sprite_11",
                        800,
                        0,
                        0,
                        0.0f,
                        0.0f,
                        0.0f,
                        3.0f};

  database["bandage"] = {"bandage",
                         "Sterile Bandage",
                         ItemCategory::Bandage,
                         "sprite_97",
                         250,
                         0,
                         0,
                         0.0f,
                         0.0f,
                         0.0f,
                         1.5f};

  database["splint"] = {"splint",
                        "Surgical Splint",
                        ItemCategory::Splint,
                        "sprite_302",
                        600,
                        0,
                        0,
                        0.0f,
                        0.0f,
                        0.0f,
                        3.5f};

  database["painkiller"] = {"painkiller",
                            "Painkiller Pills",
                            ItemCategory::Painkiller,
                            "sprite_338",
                            400,
                            0,
                            0,
                            0.0f,
                            0.0f,
                            0.0f,
                            2.0f};

  database["extraction_beacon"] = {"extraction_beacon",
                                   "Extraction Beacon",
                                   ItemCategory::Valuable,
                                   "sprite_274",
                                   3000,
                                   0,
                                   0,
                                   0.0f,
                                   0.0f,
                                   0.0f,
                                   1.0f};

  database["flashbang"] = {"flashbang", "Flashbang", ItemCategory::Grenade,
                           "sprite_55", 450,         0,
                           0,           0.0f,        0.0f,
                           0.0f,        0.6f};
  database["smoke"] = {"smoke",
                       "Smoke Grenade",
                       ItemCategory::Grenade,
                       "sprite_55",
                       400,
                       0,
                       0,
                       0.0f,
                       0.0f,
                       0.0f,
                       0.6f};

  database["m4"] = {"m4",         "M4 Carbine", ItemCategory::Weapon,
                    "sprite_143", 5200,         26,
                    30,           0.09f,        2.1f,
                    0.0f,         2.0f,         0.7f,
                    0.85f,        1.1f,         0.0f};
  database["svd"] = {"svd",        "SVD Marksman", ItemCategory::Weapon,
                     "sprite_145", 7800,           62,
                     10,           0.55f,          3.0f,
                     0.0f,         2.0f,           0.25f,
                     0.5f,         3.2f,           0.15f};
  database["ammo_545_ap"] = {"ammo_545_ap", "5.45x39mm AP", ItemCategory::Ammo,
                             "sprite_12", 900};

  database["ration"] = {"ration",
                        "Field Ration",
                        ItemCategory::Food,
                        "sprite_96",
                        350,
                        0,
                        0,
                        0.0f,
                        0.0f,
                        0.0f,
                        1.5f};
  database["water"] = {"water",
                       "Water Canteen",
                       ItemCategory::Food,
                       "sprite_126",
                       300,
                       0,
                       0,
                       0.0f,
                       0.0f,
                       0.0f,
                       1.0f};

  database["gold"] = {"gold", "Gold Bar", ItemCategory::Valuable, "sprite_182",
                      6000};
  database["money_bag"] = {"money_bag", "Money Bag", ItemCategory::Valuable,
                           "sprite_183", 3500};
  database["battery"] = {"battery", "High-Cap Battery", ItemCategory::Valuable,
                         "sprite_82", 2800};
}
