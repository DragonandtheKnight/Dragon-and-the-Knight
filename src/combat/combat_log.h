#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

enum class CombatLogEventType {
  kCardPlayed,
  kEnemyAction,
  kDamage,
  kHeal,
  kShieldGained,
  kShieldLost,
  kEnemyDefeated,
  kRoundStarted,
  kBuffAdded,
  kBuffTriggered,
  kBuffExpired,
};

enum class CombatLogTarget { kNone, kPlayer, kEnemy };
enum class CombatLogSource { kNone, kPlayer, kEnemy };

struct CombatLogEntry {
  CombatLogEventType type;
  std::string action_name;
  CombatLogTarget target = CombatLogTarget::kNone;
  // Set only for kEnemy targets.
  std::optional<int> enemy_slot = std::nullopt;
  // Positive magnitude of a numeric change, or zero for other events.
  int amount = 0;
  CombatLogSource source = CombatLogSource::kNone;
  // Set only for kEnemy sources.
  std::optional<int> source_enemy_slot = std::nullopt;
  // Zero for entries that have not been assigned to a combat round.
  int round_number = 0;
  // Buff additions report the new total, triggers include the current tick,
  // and expiry reports zero.
  std::optional<int> buff_remaining_rounds = std::nullopt;
};

class CombatLog {
 public:
  void AddEntry(CombatLogEntry entry) { entries_.push_back(std::move(entry)); }

  void Clear() { entries_.clear(); }

  const std::vector<CombatLogEntry>& GetEntries() const { return entries_; }

 private:
  std::vector<CombatLogEntry> entries_;
};
