#include "combat/combat.h"

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "card/effect_context.h"
#include "card/target_type.h"
#include "combat/buff.h"
#include "combat/combat_log.h"
#include "combat/enemy_skill_cards.h"

namespace {

struct EffectSnapshot {
  Combat::StateSnapshot combatants;
  std::vector<BuffInfo> buffs;
};

void AppendHpAndShieldChanges(const Combat::CombatantSnapshot& before,
                              const Combat::CombatantSnapshot& after,
                              CombatLogTarget target,
                              std::optional<int> enemy_slot,
                              std::vector<CombatLogEntry>& entries) {
  const int hp_change = after.hp - before.hp;
  if (hp_change != 0) {
    const auto type =
        hp_change < 0 ? CombatLogEventType::kDamage : CombatLogEventType::kHeal;
    entries.push_back({type, {}, target, enemy_slot, std::abs(hp_change)});
  }

  const int shield_change = after.shield - before.shield;
  if (shield_change != 0) {
    const auto type = shield_change < 0 ? CombatLogEventType::kShieldLost
                                        : CombatLogEventType::kShieldGained;
    entries.push_back({type, {}, target, enemy_slot, std::abs(shield_change)});
  }
}

}  // namespace

Combat::Combat(Player& player, const std::vector<Enemy*>& slots)
    : player_(player),
      enemies_(slots),
      current_ap_(0),
      next_ap_(0),
      next_acts_(kMaxEnemySlots, EnemySkill::kAlreadyDead) {
  if (enemies_.size() != static_cast<std::size_t>(Combat::kMaxEnemySlots)) {
    throw std::invalid_argument(
        "Combat::Combat: expected exactly 4 enemy slots");
  }
  for (Enemy* enemy : enemies_) {
    if (enemy == nullptr) {
      throw std::invalid_argument(
          "Combat::Combat: enemy slot must not be null");
    }
  }
}

int Combat::GetCurrentAp() const { return current_ap_; }

int Combat::GetNextAp() const { return next_ap_; }

void Combat::AddNextAp(int amount) {
  if (amount <= 0) {
    return;
  }
  next_ap_ += amount;
}

Enemy* Combat::GetEnemy(int slot) const {
  if (slot < 0 || slot >= kMaxEnemySlots) {
    throw std::invalid_argument("Combat::GetEnemy: slot is out of range");
  }
  return enemies_[slot];
}

EnemySkill Combat::GetNextAct(int slot) const {
  if (slot < 0 || slot >= kMaxEnemySlots) {
    throw std::invalid_argument("Combat::GetNextAct: slot is out of range");
  }
  return next_acts_[slot];
}

const Card* Combat::GetNextActCard(int slot) const {
  return GetSkillCard(next_acts_[slot]);
}

bool Combat::IsOver() const {
  if (!player_.IsAlive()) {
    return true;
  }
  for (int slot = 0; slot < kMaxEnemySlots; ++slot) {
    if (enemies_[slot]->IsAlive()) {
      return false;
    }
  }
  return true;
}

Combat::StateSnapshot Combat::CaptureSnapshot() const {
  StateSnapshot snapshot;
  snapshot.player = {player_.GetHp(), player_.GetShield(), player_.IsAlive()};
  for (int slot = 0; slot < kMaxEnemySlots; ++slot) {
    const Enemy& enemy = *enemies_[slot];
    if (!enemy.IsEmpty()) {
      snapshot.enemy_slots[slot] =
          CombatantSnapshot{enemy.GetHp(), enemy.GetShield(), enemy.IsAlive()};
    }
  }
  return snapshot;
}

std::vector<CombatLogEntry> Combat::CompareSnapshots(
    const StateSnapshot& before, const StateSnapshot& after) {
  std::vector<CombatLogEntry> entries;
  AppendHpAndShieldChanges(before.player, after.player,
                           CombatLogTarget::kPlayer, std::nullopt, entries);

  for (int slot = 0; slot < kMaxEnemySlots; ++slot) {
    const auto& before_enemy = before.enemy_slots[slot];
    const auto& after_enemy = after.enemy_slots[slot];
    if (!before_enemy || !after_enemy) {
      continue;
    }

    AppendHpAndShieldChanges(*before_enemy, *after_enemy,
                             CombatLogTarget::kEnemy, slot, entries);
    if (before_enemy->is_alive && !after_enemy->is_alive) {
      entries.push_back({CombatLogEventType::kEnemyDefeated,
                         {},
                         CombatLogTarget::kEnemy,
                         slot,
                         0});
    }
  }
  return entries;
}

void Combat::AppendLogEntry(CombatLogEntry entry) {
  entry.round_number = round_number_;
  log_.AddEntry(std::move(entry));
}

void Combat::ConfigureEffectLogging(EffectContext& context,
                                    std::string action_name,
                                    CombatLogSource source,
                                    std::optional<int> source_enemy_slot) {
  const auto before = std::make_shared<EffectSnapshot>();
  context.before_effect = [this, before](const EffectContext&) {
    before->combatants = CaptureSnapshot();
    before->buffs = buff_.GetBuffs();
  };
  context.after_effect = [this, before, action_name = std::move(action_name),
                          source, source_enemy_slot](const EffectContext&) {
    for (CombatLogEntry& entry :
         CompareSnapshots(before->combatants, CaptureSnapshot())) {
      entry.action_name = action_name;
      entry.source = source;
      entry.source_enemy_slot = source_enemy_slot;
      AppendLogEntry(std::move(entry));
    }
    for (const BuffInfo& buff : buff_.GetBuffs()) {
      const auto previous = std::find_if(
          before->buffs.begin(), before->buffs.end(),
          [&buff](const BuffInfo& info) { return info.name == buff.name; });
      if (previous == before->buffs.end() ||
          buff.remaining_rounds > previous->remaining_rounds) {
        CombatLogEntry entry{CombatLogEventType::kBuffAdded, buff.name};
        entry.source = source;
        entry.source_enemy_slot = source_enemy_slot;
        entry.buff_remaining_rounds = buff.remaining_rounds;
        AppendLogEntry(std::move(entry));
      }
    }
  };
}

void Combat::SetRules(const CombatRules& rules) { rules_ = rules; }

const CombatRules& Combat::GetRules() const { return rules_; }

int Combat::GetRound() const { return round_number_; }

int Combat::GetEnemyDamagePercent() const {
  return GetEnemyDamagePercentForRound(round_number_);
}

int Combat::GetEnemyDamagePercentForRound(int round) const {
  int percent = rules_.enemy_damage_percent;
  if (rules_.enrage_round > 0 && round >= rules_.enrage_round) {
    const int rounds = round - rules_.enrage_round + 1;
    percent += rules_.enrage_percent * rounds;
  }
  return percent;
}

void Combat::StartBattle() {
  log_.Clear();
  Deck& deck = player_.GetDeck();
  deck.StartBattle();
  deck.Shuffle();
  deck.Draw(kHandSize);
  int slot;
  for (slot = 0; slot < kMaxEnemySlots; slot++) {
    next_acts_[slot] = enemies_[slot]->CalculateMove();
  }
  current_ap_ = kDefaultApPerTurn;
  next_ap_ = kDefaultApPerTurn;
  round_number_ = 1;
  AppendLogEntry({CombatLogEventType::kRoundStarted, {}});
}

bool Combat::UseCard(int card_index, int target_slot) {
  const std::vector<Card>& hand = player_.GetDeck().GetHand();
  if (target_slot < -1 || target_slot >= kMaxEnemySlots) {
    return false;
  }
  if (card_index < 0 || static_cast<std::size_t>(card_index) >= hand.size()) {
    return false;
  }
  int cost = hand[card_index].GetCost();
  if (current_ap_ < cost) {
    return false;
  }
  Enemy* target = nullptr;
  if (target_slot == -1) {
    target = nullptr;
  } else if (target_slot >= 0 && target_slot < kMaxEnemySlots) {
    target = enemies_[target_slot];
    if (target->IsEmpty()) {
      return false;
    }
    if (!target->IsAlive()) {
      return false;
    }
  }
  const std::vector<TargetType> target_types =
      hand[card_index].GetEffectTargetTypes();
  for (std::size_t i = 0; i < target_types.size(); ++i) {
    if (hand[card_index].EffectUsesExplicitTargeting(i) &&
        target_types[i] == TargetType::kSingleEnemy && target == nullptr) {
      return false;
    }
  }
  current_ap_ -= cost;
  // The card leaves the hand before it resolves so an effect that changes the
  // hand cannot shift its index. It is already in the discard pile while it
  // resolves, so a draw effect that reshuffles can draw it back.
  Card played = hand[card_index];
  player_.GetDeck().DiscardPlayedCard(card_index);
  EffectContext ctx;
  ctx.player = &player_;
  ctx.target = target;
  ctx.enemies = &enemies_;
  ctx.deck = &player_.GetDeck();
  ctx.combat = this;
  ctx.caster_player = &player_;
  ctx.target_player = &player_;
  ctx.target_enemy = target;
  ctx.player_targets = {&player_};
  ctx.enemy_targets = enemies_;
  ctx.player_heal_percent = rules_.player_heal_percent;
  CombatLogEntry action{CombatLogEventType::kCardPlayed, played.GetName()};
  action.source = CombatLogSource::kPlayer;
  ConfigureEffectLogging(ctx, action.action_name, action.source);
  AppendLogEntry(std::move(action));
  played.ApplyEffect(ctx);
  return true;
}

void Combat::ResolveOneSkill(EnemySkill skill, int slot) {
  const Card* card = GetSkillCard(skill);
  if (card == nullptr) {
    return;
  }
  Enemy* target = enemies_[slot];
  EffectContext ctx;
  ctx.player = &player_;
  ctx.target = target;
  ctx.enemies = &enemies_;
  ctx.deck = nullptr;
  ctx.combat = this;
  ctx.caster_enemy = target;
  ctx.target_player = &player_;
  ctx.player_targets = {&player_};
  ctx.enemy_targets = enemies_;
  ctx.enemy_damage_percent = GetEnemyDamagePercent();
  CombatLogEntry action{CombatLogEventType::kEnemyAction, card->GetName()};
  action.source = CombatLogSource::kEnemy;
  action.source_enemy_slot = slot;
  ConfigureEffectLogging(ctx, action.action_name, action.source,
                         action.source_enemy_slot);
  AppendLogEntry(std::move(action));
  card->ApplyEffect(ctx);
}

void Combat::ResolveEnemySkills() {
  int slot;
  for (slot = 0; slot < kMaxEnemySlots; slot++) {
    if (enemies_[slot]->IsAlive()) {
      ResolveOneSkill(next_acts_[slot], slot);
    }
  }
}

void Combat::EndRound() {
  if (!player_.IsAlive()) {
    return;
  }
  int slot;
  for (slot = 0; slot < kMaxEnemySlots; slot++) {
    enemies_[slot]->ClearShield();
  }
  ResolveEnemySkills();
  if (!player_.IsAlive()) {
    return;
  }
  player_.ResetShield();
  player_.GetDeck().DiscardHand();
  player_.GetDeck().Draw(kHandSize);
  EffectContext ctx;
  ctx.player = &player_;
  ctx.target = nullptr;
  ctx.enemies = &enemies_;
  ctx.deck = &player_.GetDeck();
  ctx.combat = this;
  ctx.caster_player = &player_;
  ctx.enemy_targets = enemies_;
  ctx.player_heal_percent = rules_.player_heal_percent;
  current_ap_ += next_ap_;
  if (current_ap_ > player_.GetMaxEnergy()) {
    current_ap_ = player_.GetMaxEnergy();
  }
  next_ap_ = kDefaultApPerTurn;
  ++round_number_;
  AppendLogEntry({CombatLogEventType::kRoundStarted, {}});

  BuffTickHooks hooks;
  hooks.before_tick = [this](const Card& card, EffectContext& tick_context,
                             int remaining_rounds) {
    CombatLogEntry trigger{CombatLogEventType::kBuffTriggered, card.GetName()};
    trigger.source = CombatLogSource::kPlayer;
    trigger.buff_remaining_rounds = remaining_rounds;
    ConfigureEffectLogging(tick_context, trigger.action_name, trigger.source);
    AppendLogEntry(std::move(trigger));
  };
  hooks.on_expired = [this](const Card& card) {
    CombatLogEntry expiry{CombatLogEventType::kBuffExpired, card.GetName()};
    expiry.source = CombatLogSource::kPlayer;
    expiry.buff_remaining_rounds = 0;
    AppendLogEntry(std::move(expiry));
  };
  buff_.ApplyBuffs(ctx, hooks);
  for (slot = 0; slot < kMaxEnemySlots; slot++) {
    next_acts_[slot] = enemies_[slot]->CalculateMove();
  }
}

Buff& Combat::GetBuff() { return buff_; }

const Buff& Combat::GetBuff() const { return buff_; }

const CombatLog& Combat::GetLog() const { return log_; }

const Card* Combat::GetSkillCard(EnemySkill skill) const {
  return GetEnemySkillCard(skill);
}
