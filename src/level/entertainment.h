#pragma once

#include "game/rng.h"
#include "level/level.h"

class Entertainment : public Level {
 public:
  Entertainment(int id, int coin_cost, Rng& rng);

  void Enter(Player& player) override;
  int Roll();
  int CalculateReward(int roll) const;

  int GetCoinCost() const;
  // The result of the last Enter. The roll is 0 if the player could not pay.
  int GetLastRoll() const;
  int GetReward() const;

 private:
  int coin_cost_;
  int last_roll_ = 0;
  int reward_ = 0;
  Rng& rng_;
};
