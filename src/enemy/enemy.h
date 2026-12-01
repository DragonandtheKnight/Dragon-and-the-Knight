#pragma once

#include <cstdint>
#include <vector>

#include "enemy/enemy_skill.h"
#include "enemy/enemy_type.h"
#include "game/rng.h"

class Enemy {
 public:
  Enemy(EnemyType name, int max_hp, int difficulty, int level,
        std::uint32_t seed);
  virtual ~Enemy() = default;

  EnemyType GetName() const;
  void TakeDamage(int dmg);
  int GetHp() const;
  int GetMaxHp() const;
  // Sets max HP, at least 1, and refills HP to it. For setting up a battle.
  void SetMaxHp(int max_hp);
  void Heal(int heal);
  int GetDifficulty() const;
  int GetLevel() const;
  void AddShield(int shield);
  void ClearShield();
  int GetShield() const;
  bool IsAlive() const;
  bool IsEmpty() const;
  virtual EnemySkill CalculateMove() = 0;

 protected:
  Rng rng_;
  std::vector<EnemySkill> skills_;

 private:
  EnemyType name_;
  int hp_;
  int max_hp_;
  int difficulty_;
  int shield_;
  int level_;
  bool is_alive_;
};
