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

// Chooses the enemies of ordinary combat levels so that their difficulties add
// up to a wanted range. It is the only part of the map that knows the enemy
// classes.
class EncounterGenerator {
 public:
  static constexpr int kMinEnemies = 2;
  static constexpr int kMaxEnemies = 4;

  // Prepares for encounters whose total difficulty is at most max_total.
  explicit EncounterGenerator(int max_total);

  // From kMinEnemies to kMaxEnemies enemies, in battle order, whose
  // difficulties add up to a value from min_total to max_total. Throws
  // std::invalid_argument if max_total is above what the generator was
  // prepared for, and std::runtime_error if no group fits the range.
  std::vector<EnemySpec> Generate(int min_total, int max_total, Rng& rng) const;

 private:
  // An enemy an ordinary combat level may hold, with the difficulty it adds.
  struct Option {
    EnemySpec spec;
    int difficulty;
  };

  // True if count enemies can add up to exactly total difficulty.
  bool CanReach(int count, int total) const;

  std::vector<Option> options_;
  // reachable_[count][total] holds the answers of CanReach.
  std::vector<std::vector<bool>> reachable_;
};
