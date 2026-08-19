# Known rough edges and a plan for them

Nothing here is broken. These are places where the code works but is harder to
read or change than it needs to be. They are listed roughly in order of how
much pain they cause.

---

## 1. `Game2DEngine::Update()` is 1134 lines

`src/game/game_engine_update.cpp`

This is the single biggest readability problem left in the code base. It was
deliberately **not** split during the modularisation pass, because moving a
function between files is mechanical and verifiable by the compiler, whereas
carving up a function body is a semantic change that needs play-testing to
confirm.

### Why it is hard to split

The body carries a lot of shared local state across its length. Before
extracting anything, note what crosses block boundaries:

| Local | Written at | Read at |
|---|---|---|
| `speedMult` | medical check | movement |
| `moveX`, `isRunning`, `terrainMult` | input block | movement, animation |
| `targetSpeed` | movement | animation frame timing |
| `dt` | parameter | everywhere |

`speedMult`, `moveX`, `isRunning` and `terrainMult` are the only genuinely
awkward ones. Everything after the movement section reads and writes *member*
state only, which is what makes the back two thirds easy to extract.

### Suggested decomposition

Line numbers are offsets from the start of `Update()`. Extract from the bottom
up — the later blocks have the fewest local dependencies, so each step is
independently testable.

| Order | Lines | Proposed method | Local deps |
|---|---|---|---|
| 1 | 620–915 | `UpdateEnemyAI(float dt)` | none — 296 lines, the largest single win |
| 2 | 433–619 | `UpdateBullets(float dt)` | none |
| 3 | 989–1084 | `UpdateGrenades(float dt)` | none |
| 4 | 1085–1091 | fold into `UpdateGrenades` | none |
| 5 | 916–973 | `UpdateEnemyInfighting()` | none |
| 6 | 1092–1122 | `UpdateExtraction(float dt)` | none |
| 7 | 974–988 | `UpdateGroundItemMagnet()` | none |
| 8 | 255–400 | `UpdateWorldEvents(float dt)` — blockade, airdrop, patrol, exit change, zone heat, reinforcements, doors | none |
| 9 | 227–254 | `UpdateCurrentZone()` | none |
| 10 | 176–226 | `UpdatePlayerActions(float dt)` — fire release, AP toggle, ping, cast interruption, timers | none |
| 11 | 1123–1134 | `UpdateCameraAndFacing(float dt)` | none |
| 12 | 61–175 | `UpdatePlayerMovement(float dt)` | **all four locals** — do this last |

Steps 1–11 are pure cut-and-paste: the extracted block only touches members and
`dt`. Step 12 is the one that needs thought; the cleanest treatment is a small
struct:

```cpp
// Movement inputs resolved once per frame, shared between the movement
// integration and the walk-cycle animation.
struct MovementIntent {
  float moveX = 0.0f;        // -1, 0 or +1
  bool  running = false;
  float speedMult = 1.0f;    // injury and low-stat penalties
  float terrainMult = 1.0f;  // surface under the player's feet
};

MovementIntent ReadMovementIntent() const;
void ApplyMovement(const MovementIntent &intent, float dt);
```

After all twelve steps `Update()` becomes roughly forty lines of ordered calls,
which is the real goal — the reading order of the simulation becomes visible at
a glance instead of being buried.

### How to verify each step

There is no test suite, so lean on the compiler and on determinism:

1. Extract one block. Build with `-DEMBER_SCAR_WERROR=ON`. An unnoticed
   dependency on a local shows up as a compile error, not a silent bug.
2. Play one raid on each map. Map layout is seeded from
   `MapDef::layoutSeed`, so the world generation is reproducible run to run;
   only combat outcomes vary.
3. Commit each extraction separately, so a regression can be bisected.

---

## 2. `Game2DEngine` is a god object

`src/game/game_engine.h` — around 120 data members covering player state, world
contents, AI, UI timers, the persistent stash and lifetime statistics.

The awkward part is that it mixes two lifetimes: things reset every raid
(`playerPos`, `enemies`, `bullets`) and things that persist across raids
(`stash`, `money`, `xp`, `statDeaths`, `achievements`). `Init()` has to
remember which is which, and getting that wrong is a save-corruption bug rather
than a crash.

Suggested split, in order of value:

```cpp
struct PlayerProfile {   // persists: stash, money, xp, stats, achievements,
                         // reputation, unlocks
};
struct RaidState {       // reset every raid: player pos/vel, entities, timers,
                         // zone heat, mission progress
};
class Game2DEngine {
  PlayerProfile profile;
  RaidState raid;
};
```

`Init()` then becomes `raid = RaidState{};` plus level generation, and it
becomes impossible to accidentally wipe the stash or accidentally carry a
bullet between raids.

This is a larger change than the `Update()` split and touches the lobby UI,
which reads profile fields directly. Worth doing before adding a save system;
not urgent otherwise.

---

## 3. Parallel arrays indexed by enum have no length check

Three pairs of arrays must stay the same length as their enum, with nothing
enforcing it:

| Enum | Arrays |
|---|---|
| `InputAction` / `ACT_COUNT` | `BIND_DEFAULT`, `g_bind`, `ACTION_LOC` |
| `LocKey` / `LOC_COUNT` | `LOC` |
| `SfxId` / `SFX_COUNT` | the `switch` tables in `BasePriority`, `BaseVolume` |

`BIND_DEFAULT` and `ACTION_LOC` are declared with an explicit `[ACT_COUNT]`
bound, so a *missing* row is zero-filled silently and an *extra* row is a
compile error. `LOC` is declared `[LOC_COUNT][LANG_COUNT]` and behaves the
same way.

A one-line guard catches the missing-row case:

```cpp
static_assert(std::size(BIND_DEFAULT) == ACT_COUNT,
              "BIND_DEFAULT must have one entry per InputAction");
```

…which only helps if the array is declared without an explicit bound. Changing
`const InputBinding BIND_DEFAULT[ACT_COUNT]` to `BIND_DEFAULT[]` plus a
`static_assert` turns a silent zero-fill into a build failure. Same treatment
applies to `ACTION_LOC` and `LOC`.

`GAME_MAPS` already uses this pattern — see `src/game/map_def.cpp`.

---

## 4. `zoneHeat[4]` and `reinforceCooldown[4]` hardcode the zone limit

`MapDef::zones` is `ZoneDef[4]` and `zoneCount` is at most 4, so the arrays are
correctly sized today. The `4` is repeated in five places though, and
`AddHeat()` guards with a literal `z < 4`. A named constant
(`constexpr int MAX_ZONES = 4;` in `map_def.h`) makes the coupling explicit and
makes raising the limit a one-line change.

Likewise `Manager::voiceInfo[SFX_COUNT][4]` hardcodes `4` where `MAX_VOICES`
already exists as a constant with the value 4.

---

## 5. `achievements` is a `std::vector<bool>`

`std::vector<bool>(4, false)` for a fixed set of four achievements. A
`std::array<bool, 4>` — or better, a named enum plus `std::array` — avoids the
bit-packing specialisation and makes the indices self-documenting. Currently
the meaning of `achievements[2]` lives only in `CheckAchievements()`.

---

## 6. String ids for items are looked up on hot paths

`ItemDatabase::GetDef()` does a binary search over a `FlatMap<ItemDef>` keyed by
`std::string`. It is called per shot and per collision. The table is small and
this has not shown up as a problem, but if the profiler ever points here, the
fix is to resolve ids to indices once at load time and pass `ItemId` handles
around instead of strings.

Filed as a note, not a recommendation — do not do this speculatively.

---

## 7. No automated tests

The pure-logic parts are testable without a window: `FlatMap`, `Random`,
`ExtractFontFromTtc`, `ClassifyZone`, `LimbFromRelativeY`, `SegmentHitsCircle`,
`ResolveLanding`, `ResolveHorizontal`, damage-after-armour maths, and the
settings file parser.

`ExtractFontFromTtc` in particular parses untrusted binary data from a file on
disk and would benefit from a few malformed-input cases. It already bounds-
checks carefully; tests would keep it that way.

A single `tests/` target with any lightweight framework (or no framework at
all — `assert` in a `main()` is enough to start) would cover all of the above
without needing a GPU.
