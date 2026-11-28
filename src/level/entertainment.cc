#include "level/entertainment.h"

#include <algorithm>

#include "level/level_type.h"
#include "player/player.h"

Entertainment::Entertainment(int id, int coin_cost, Rng& rng)
    : Level(id, LevelType::kEntertainment, false),
      coin_cost_(std::max(0, coin_cost)),
      rng_(rng) {}

void Entertainment::Enter(Player& player) {
  last_roll_ = 0;
  reward_ = 0;
  if (!player.SpendGold(coin_cost_)) {
    return;
  }

  last_roll_ = Roll();
  reward_ = CalculateReward(last_roll_);
  player.GainGold(reward_);
}

int Entertainment::GetCoinCost() const { return coin_cost_; }

int Entertainment::GetLastRoll() const { return last_roll_; }

int Entertainment::GetReward() const { return reward_; }

int Entertainment::Roll() { return rng_.UniformInt(1, 6); }

int Entertainment::CalculateReward(int roll) const {
  switch (roll) {
    case 1:
    case 2:
      return 0;
    case 3:
    case 4:
      return coin_cost_ * 2;
    case 5:
      return coin_cost_ * 3;
    case 6:
      return coin_cost_ * 5;
    default:
      return 0;
  }
}
