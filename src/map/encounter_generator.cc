#include "map/encounter_generator.h"

#include <stdexcept>
#include <utility>
#include <vector>

#include "enemy/enemy.h"
#include "enemy/giant.h"
#include "enemy/goblin.h"
#include "enemy/shaman.h"
#include "enemy/slime.h"
#include "game/rng.h"

static constexpr int kMaxEnemyLevel = 3;

EncounterGenerator::EncounterGenerator(int max_total) {
  if (max_total < 0) {
    throw std::invalid_argument("The largest total difficulty is negative");
  }

  // The type and the difficulty are read from the enemy classes so they are
  // written in one place only.
  const auto add = [this](const Enemy& enemy) {
    options_.push_back(
        {{enemy.GetName(), enemy.GetLevel()}, enemy.GetDifficulty()});
  };
  for (int level = 1; level <= kMaxEnemyLevel; ++level) {
    add(Goblin(level, 0));
    add(Slime(level, 0));
    add(Shaman(level, 0));
    add(Giant(level, 0));
  }

  reachable_.assign(kMaxEnemies + 1, std::vector<bool>(max_total + 1, false));
  reachable_[0][0] = true;
  for (int count = 1; count <= kMaxEnemies; ++count) {
    for (int total = 0; total <= max_total; ++total) {
      for (const auto& option : options_) {
        if (option.difficulty > 0 &&
            CanReach(count - 1, total - option.difficulty)) {
          reachable_[count][total] = true;
          break;
        }
      }
    }
  }
}

bool EncounterGenerator::CanReach(int count, int total) const {
  return total >= 0 && reachable_[count][total];
}

// Picks how many enemies and what total to aim for, then one enemy at a time,
// keeping only choices the rest can still complete. It never has to retry.
std::vector<EnemySpec> EncounterGenerator::Generate(int min_total,
                                                    int max_total,
                                                    Rng& rng) const {
  if (max_total >= static_cast<int>(reachable_[0].size())) {
    throw std::invalid_argument("The total difficulty is out of range");
  }

  std::vector<std::pair<int, int>> plans;
  for (int count = kMinEnemies; count <= kMaxEnemies; ++count) {
    for (int total = min_total; total <= max_total; ++total) {
      if (CanReach(count, total)) {
        plans.emplace_back(count, total);
      }
    }
  }
  if (plans.empty()) {
    throw std::runtime_error("No encounter fits the difficulty budget");
  }
  const auto [count, total] =
      plans[rng.PickIndex(static_cast<int>(plans.size()))];

  std::vector<EnemySpec> encounter;
  int remaining = total;
  for (int left = count; left > 0; --left) {
    std::vector<const Option*> fitting;
    for (const auto& option : options_) {
      if (option.difficulty > 0 &&
          CanReach(left - 1, remaining - option.difficulty)) {
        fitting.push_back(&option);
      }
    }
    const Option& chosen =
        *fitting[rng.PickIndex(static_cast<int>(fitting.size()))];
    encounter.push_back(chosen.spec);
    remaining -= chosen.difficulty;
  }
  return encounter;
}
