#pragma once

#include <vector>

#include "enemy/enemy_type.h"
#include "game/rng.h"

// One enemy of an encounter: which variant it is and its level. It is a plain
// value with no combat state, so whoever starts the battle builds the Enemy.
struct EnemySpec {
  EnemyType type;
  int level;
};

// How a difficulty shapes ordinary encounters.
struct EncounterSettings {
  // Added to the difficulty budget of every encounter.
  int budget_offset = 0;
  // Relative chances of one, two and three enemies.
  int one_weight = 10;
  int two_weight = 50;
  int three_weight = 40;
};

// Chooses the enemies of ordinary combat levels. Slimes and Goblins are
// minions; Shamans and Giants are heavies, at most one per encounter. An enemy
// of level L appears from floor L on. A lone enemy is a heavy of the floor's
// level. Two or three enemies add up to the column's difficulty budget.
class EncounterGenerator {
 public:
  static constexpr int kMaxEnemies = 3;
  static constexpr int kMaxLevel = 3;

  explicit EncounterGenerator(EncounterSettings settings = {});

  // The enemies of an ordinary combat level at column (from 0) of floor (from
  // 1 to kMaxLevel), in battle order. Throws std::invalid_argument for a floor
  // or column out of range.
  std::vector<EnemySpec> Generate(int floor, int column, Rng& rng) const;

 private:
  struct Option {
    EnemySpec spec;
    int difficulty;
    bool heavy;
  };

  std::vector<Option> OptionsFor(int floor) const;

  EncounterSettings settings_;
  std::vector<Option> options_;
};
