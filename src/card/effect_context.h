#pragma once

#include <functional>
#include <vector>

// Scales amount by percent, rounding to the nearest whole point.
inline int ScaleByPercent(int amount, int percent) {
  return (amount * percent + 50) / 100;
}

class Player;
class Enemy;
class Deck;
class Combat;

// The caller keeps the pointed-to objects alive during effect execution.
struct EffectContext {
  // Legacy fields used by existing cards, skills, and buffs.
  Player* player = nullptr;
  Enemy* target = nullptr;
  const std::vector<Enemy*>* enemies = nullptr;
  Deck* deck = nullptr;
  Combat* combat = nullptr;

  // Explicit targeting uses exactly one caster and the resolved recipients.
  Player* caster_player = nullptr;
  Enemy* caster_enemy = nullptr;
  Player* target_player = nullptr;
  Enemy* target_enemy = nullptr;
  std::vector<Player*> player_targets;
  std::vector<Enemy*> enemy_targets;

  // Difficulty scaling, set by Combat. Enemy attacks on the player and heals
  // on the player are multiplied by these percentages.
  int enemy_damage_percent = 100;
  int player_heal_percent = 100;

  using EffectCallback = std::function<void(const EffectContext&)>;
  EffectCallback before_effect;
  EffectCallback after_effect;
};
