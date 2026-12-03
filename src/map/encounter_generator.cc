#include "map/encounter_generator.h"

#include <algorithm>
#include <stdexcept>
#include <vector>

#include "enemy/enemy.h"
#include "enemy/giant.h"
#include "enemy/goblin.h"
#include "enemy/shaman.h"
#include "enemy/slime.h"
#include "game/rng.h"

namespace {

// Floor 1 only has level 1 minions, so two or three of them add up to 2 or 3.
constexpr int kFloorOneBudget = 2;
// Columns before this one halve the chance of three enemies.
constexpr int kCrowdedFromColumn = 2;

}  // namespace

EncounterGenerator::EncounterGenerator(EncounterSettings settings)
    : settings_(settings) {
  if (settings.one_weight < 0 || settings.two_weight < 0 ||
      settings.three_weight < 0 ||
      settings.two_weight + settings.three_weight == 0) {
    throw std::invalid_argument("The enemy count weights are invalid");
  }
  // The type and the difficulty are read from the enemy classes so they are
  // written in one place only.
  const auto add = [this](const Enemy& enemy, bool heavy) {
    options_.push_back(
        {{enemy.GetName(), enemy.GetLevel()}, enemy.GetDifficulty(), heavy});
  };
  for (int level = 1; level <= kMaxLevel; ++level) {
    add(Slime(level, 0), false);
    add(Goblin(level, 0), false);
    add(Shaman(level, 0), true);
    add(Giant(level, 0), true);
  }
}

std::vector<EncounterGenerator::Option> EncounterGenerator::OptionsFor(
    int floor) const {
  std::vector<Option> options;
  for (const Option& option : options_) {
    if (option.spec.level <= floor && (floor > 1 || !option.heavy)) {
      options.push_back(option);
    }
  }
  return options;
}

std::vector<EnemySpec> EncounterGenerator::Generate(int floor, int column,
                                                    Rng& rng) const {
  if (floor < 1 || floor > kMaxLevel) {
    throw std::invalid_argument("The floor is out of range");
  }
  if (column < 0) {
    throw std::invalid_argument("The column is out of range");
  }

  int one = floor == 1 ? 0 : settings_.one_weight;
  int two = settings_.two_weight;
  int three = settings_.three_weight;
  if (column < kCrowdedFromColumn) {
    two += three - three / 2;
    three /= 2;
  }
  const int roll = rng.UniformInt(1, one + two + three);
  const int count = roll <= one ? 1 : roll <= one + two ? 2 : 3;

  const std::vector<Option> options = OptionsFor(floor);
  if (count == 1) {
    std::vector<const Option*> leaders;
    for (const Option& option : options) {
      if (option.heavy && option.spec.level == floor) {
        leaders.push_back(&option);
      }
    }
    return {leaders[rng.PickIndex(static_cast<int>(leaders.size()))]->spec};
  }

  // Every group of count enemies with at most one heavy, heavy first.
  std::vector<std::vector<const Option*>> groups;
  std::vector<const Option*> group;
  const auto fill = [&](const auto& self) -> void {
    if (static_cast<int>(group.size()) == count) {
      groups.push_back(group);
      return;
    }
    for (const Option& option : options) {
      if (!option.heavy) {
        group.push_back(&option);
        self(self);
        group.pop_back();
      }
    }
  };
  fill(fill);
  for (const Option& heavy : options) {
    if (heavy.heavy) {
      group = {&heavy};
      fill(fill);
    }
  }
  group.clear();

  const auto total = [](const std::vector<const Option*>& members) {
    int sum = 0;
    for (const Option* member : members) {
      sum += member->difficulty;
    }
    return sum;
  };
  int lowest = total(groups.front());
  int highest = lowest;
  for (const auto& members : groups) {
    lowest = std::min(lowest, total(members));
    highest = std::max(highest, total(members));
  }
  int budget = floor == 1 ? kFloorOneBudget
                          : 2 * floor + column / 2 + settings_.budget_offset;
  budget = std::clamp(budget, lowest, highest);

  // The total may be budget or one more. Half the time a heavy leads, when
  // both kinds of group fit.
  std::vector<const std::vector<const Option*>*> with_heavy;
  std::vector<const std::vector<const Option*>*> without_heavy;
  for (const auto& members : groups) {
    const int sum = total(members);
    if (sum == budget || sum == budget + 1) {
      (members.front()->heavy ? with_heavy : without_heavy).push_back(&members);
    }
  }
  const bool lead =
      !with_heavy.empty() && (without_heavy.empty() || rng.UniformInt(0, 1));
  const auto& pool = lead ? with_heavy : without_heavy;
  const auto& chosen = *pool[rng.PickIndex(static_cast<int>(pool.size()))];

  std::vector<EnemySpec> encounter;
  for (const Option* member : chosen) {
    encounter.push_back(member->spec);
  }
  return encounter;
}
