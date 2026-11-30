#pragma once

#include "level/level.h"

class Player;

// A battle on the map. The level only marks where a battle happens: Game
// builds the enemies and the Combat when the player enters it.
class CombatLevel : public Level {
 public:
  CombatLevel(int id, bool is_final_level);

  void Enter(Player& player) override;
};
