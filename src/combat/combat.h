#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "card/card.h"
#include "card/effect_context.h"
#include "combat/buff.h"
#include "combat/combat_log.h"
#include "enemy/enemy.h"
#include "enemy/enemy_skill.h"
#include "player/player.h"

// How a difficulty scales a battle. From enrage_round on, enemy damage rises
// by enrage_percent each round, so a long fight grows more dangerous.
struct CombatRules {
  int enemy_damage_percent = 100;
  int player_heal_percent = 100;
  // 0 turns enrage off.
  int enrage_round = 0;
  int enrage_percent = 0;
};

class Combat {
 public:
  static constexpr int kDefaultApPerTurn = 3;
  static constexpr int kMaxEnemySlots = 4;
  static constexpr int kHandSize = 5;

  struct CombatantSnapshot {
    int hp = 0;
    int shield = 0;
    bool is_alive = false;
  };

  struct StateSnapshot {
    CombatantSnapshot player;
    // Empty slots have no snapshot. Defeated enemies keep their slot.
    std::array<std::optional<CombatantSnapshot>, kMaxEnemySlots> enemy_slots{};
  };

  Combat(Player& player, const std::vector<Enemy*>& slots);
  virtual ~Combat() = default;
  void EndRound();
  int GetCurrentAp() const;
  int GetNextAp() const;
  void AddNextAp(int amount);
  Enemy* GetEnemy(int slot) const;
  EnemySkill GetNextAct(int slot) const;
  // The card behind slot's next act, or null for a dead or empty slot.
  const Card* GetNextActCard(int slot) const;
  bool IsOver() const;
  StateSnapshot CaptureSnapshot() const;
  // Reports net changes for the player, then enemy slots in ascending order.
  // For each combatant, report HP, shield, then enemy defeat.
  static std::vector<CombatLogEntry> CompareSnapshots(
      const StateSnapshot& before, const StateSnapshot& after);
  void StartBattle();
  bool UseCard(int card_index, int target_slot);
  Buff& GetBuff();
  const Buff& GetBuff() const;
  const CombatLog& GetLog() const;
  void SetRules(const CombatRules& rules);
  const CombatRules& GetRules() const;
  int GetRound() const;
  // Enemy damage percent this round, enrage included.
  int GetEnemyDamagePercent() const;
  int GetEnemyDamagePercentForRound(int round) const;

 private:
  Buff buff_;
  CombatRules rules_;
  CombatLog log_;
  int round_number_ = 0;
  Player& player_;
  std::vector<Enemy*> enemies_;
  int current_ap_;
  int next_ap_;
  std::vector<EnemySkill> next_acts_;
  virtual const Card* GetSkillCard(EnemySkill skill) const;
  void AppendLogEntry(CombatLogEntry entry);
  // The context is used for synchronous effect execution.
  void ConfigureEffectLogging(
      EffectContext& context, std::string action_name, CombatLogSource source,
      std::optional<int> source_enemy_slot = std::nullopt);
  void ResolveOneSkill(EnemySkill skill, int slot);
  void ResolveEnemySkills();
};
