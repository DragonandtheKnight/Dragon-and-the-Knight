#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "card/card.h"
#include "card/card_factory.h"
#include "combat/combat.h"
#include "combat/combat_log.h"
#include "enemy/empty_enemy.h"
#include "enemy/enemy.h"
#include "enemy/enemy_skill.h"
#include "enemy/enemy_type.h"
#include "enemy/goblin.h"
#include "gtest/gtest.h"
#include "player/player.h"

namespace {

constexpr std::uint32_t kSeed = 42;

std::vector<CombatLogEntry> EntriesWithoutRoundMarkers(const Combat& combat) {
  std::vector<CombatLogEntry> entries;
  for (const auto& entry : combat.GetLog().GetEntries()) {
    if (entry.type != CombatLogEventType::kRoundStarted) {
      entries.push_back(entry);
    }
  }
  return entries;
}

class CombatCardLoggingTest : public ::testing::Test {
 protected:
  void StartWithCard(const Card& card) {
    player_.GetDeck().AddCard(card);
    combat_.StartBattle();
  }

  const std::vector<CombatLogEntry>& Entries() const {
    return combat_.GetLog().GetEntries();
  }

  std::vector<CombatLogEntry> EffectEntries() const {
    std::vector<CombatLogEntry> entries;
    for (const auto& entry : Entries()) {
      if (entry.type != CombatLogEventType::kCardPlayed &&
          entry.type != CombatLogEventType::kRoundStarted) {
        entries.push_back(entry);
      }
    }
    return entries;
  }

  Player player_{"Knight", 100, kSeed};
  Goblin first_{1, kSeed};
  Goblin second_{1, kSeed + 1};
  EmptyEnemy empty_{0, kSeed + 2};
  Combat combat_{player_, {&first_, &empty_, &empty_, &second_}};
};

using CombatPlayerActionLoggingTest = CombatCardLoggingTest;
using CombatRoundLoggingTest = CombatCardLoggingTest;

class EnemyWithFixedSkill : public Enemy {
 public:
  EnemyWithFixedSkill(EnemyType type, EnemySkill skill)
      : Enemy(type, 30, 1, 1, kSeed), skill_(skill) {}

  EnemySkill CalculateMove() override { return skill_; }

 private:
  EnemySkill skill_;
};

void ExpectLoggedChange(const CombatLogEntry& entry, CombatLogEventType type,
                        const char* action_name, int amount,
                        CombatLogTarget target,
                        std::optional<int> enemy_slot = std::nullopt) {
  EXPECT_EQ(entry.type, type);
  EXPECT_EQ(entry.action_name, action_name);
  EXPECT_EQ(entry.amount, amount);
  EXPECT_EQ(entry.target, target);
  EXPECT_EQ(entry.enemy_slot, enemy_slot);
}

void ExpectLoggedSource(const CombatLogEntry& entry, CombatLogSource source,
                        std::optional<int> source_enemy_slot = std::nullopt) {
  EXPECT_EQ(entry.source, source);
  EXPECT_EQ(entry.source_enemy_slot, source_enemy_slot);
}

void ExpectLoggedAction(const CombatLogEntry& entry, CombatLogEventType type,
                        const char* action_name, CombatLogSource source,
                        std::optional<int> source_enemy_slot = std::nullopt) {
  ExpectLoggedChange(entry, type, action_name, 0, CombatLogTarget::kNone);
  ExpectLoggedSource(entry, source, source_enemy_slot);
}

}  // namespace

TEST(CombatCardIntegrationTest, SingleTargetAttacksDamageSelectedEnemy) {
  Player player("Knight", 100, kSeed);
  Goblin first(1, kSeed);
  Goblin second(1, kSeed + 1);
  EmptyEnemy empty(0, kSeed + 2);
  Combat combat(player, {&first, &second, &empty, &empty});

  player.GetDeck().AddCard(CardFactory::CreateStrike());
  player.GetDeck().AddCard(CardFactory::CreateHeavyStrike());
  combat.StartBattle();
  const int initial_hp = first.GetHp();
  ASSERT_EQ(combat.GetCurrentAp(), 3);

  const auto& hand = player.GetDeck().GetHand();
  ASSERT_EQ(hand.size(), 2U);
  const int strike_idx = hand[0].GetName() == "Strike" ? 0 : 1;
  ASSERT_TRUE(combat.UseCard(strike_idx, 0));
  EXPECT_EQ(first.GetHp(), initial_hp - 8);
  EXPECT_EQ(second.GetHp(), initial_hp);
  EXPECT_EQ(combat.GetCurrentAp(), 2);

  ASSERT_TRUE(combat.UseCard(0, 0));
  EXPECT_EQ(first.GetHp(), initial_hp - 26);
  EXPECT_EQ(second.GetHp(), initial_hp);
  EXPECT_EQ(combat.GetCurrentAp(), 0);
}

TEST(CombatCardIntegrationTest, ExecutionDealsHeavySingleTargetDamage) {
  Player player("Knight", 100, kSeed);
  Goblin enemy(2, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  Combat combat(player, {&enemy, &empty, &empty, &empty});

  player.GetDeck().AddCard(CardFactory::CreateExecution());
  combat.StartBattle();
  const int initial_hp = enemy.GetHp();
  ASSERT_EQ(initial_hp, 40);

  ASSERT_TRUE(combat.UseCard(0, 0));
  EXPECT_EQ(enemy.GetHp(), initial_hp - 34);
  EXPECT_EQ(combat.GetCurrentAp(), 0);
}

TEST(CombatCardIntegrationTest, SelfDefenseAndHealCardsWorkWithoutTargetSlot) {
  Player player("Knight", 100, kSeed);
  player.TakeDamage(30);
  Goblin enemy(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  Combat combat(player, {&enemy, &empty, &empty, &empty});

  player.GetDeck().AddCard(CardFactory::CreateDefend());
  player.GetDeck().AddCard(CardFactory::CreateRecovery());
  combat.StartBattle();

  const auto& hand = player.GetDeck().GetHand();
  ASSERT_EQ(hand.size(), 2U);
  const int defend_idx = hand[0].GetName() == "Defend" ? 0 : 1;
  ASSERT_TRUE(combat.UseCard(defend_idx, -1));
  EXPECT_EQ(player.GetShield(), 10);
  EXPECT_EQ(player.GetHp(), 70);

  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(player.GetHp(), 78);
  EXPECT_EQ(combat.GetCurrentAp(), 1);
}

TEST(CombatCardIntegrationTest, GuardFortressAndFirstAidApplySelfEffects) {
  Player player("Knight", 100, kSeed);
  player.TakeDamage(20);
  Goblin enemy(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  Combat combat(player, {&enemy, &empty, &empty, &empty});

  player.GetDeck().AddCard(CardFactory::CreateFirstAid());
  combat.StartBattle();

  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(player.GetHp(), 95);
  EXPECT_EQ(player.GetShield(), 5);
  EXPECT_EQ(combat.GetCurrentAp(), 1);

  Player defender("Knight", 100, kSeed);
  Combat guard_combat(defender, {&enemy, &empty, &empty, &empty});
  defender.GetDeck().AddCard(CardFactory::CreateGuard());
  guard_combat.StartBattle();
  ASSERT_TRUE(guard_combat.UseCard(0, -1));
  EXPECT_EQ(defender.GetShield(), 28);

  Player tank("Knight", 100, kSeed);
  Combat fortress_combat(tank, {&enemy, &empty, &empty, &empty});
  tank.GetDeck().AddCard(CardFactory::CreateFortress());
  fortress_combat.StartBattle();
  ASSERT_TRUE(fortress_combat.UseCard(0, -1));
  EXPECT_EQ(tank.GetShield(), 50);
}

TEST(CombatCardIntegrationTest, AoeCardsHitAllLivingEnemiesAndSkipDeadOrEmpty) {
  Player player("Knight", 100, kSeed);
  Goblin first(1, kSeed);
  Goblin second(1, kSeed + 1);
  Goblin dead(1, kSeed + 2);
  dead.TakeDamage(100);
  EmptyEnemy empty(0, kSeed + 3);
  Combat combat(player, {&first, &dead, &empty, &second});

  player.GetDeck().AddCard(CardFactory::CreateWhirlwind());
  player.GetDeck().AddCard(CardFactory::CreateCleave());
  combat.StartBattle();
  const int initial_hp = first.GetHp();

  ASSERT_TRUE(combat.UseCard(0, -1));
  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(first.GetHp(), initial_hp - 15);
  EXPECT_EQ(second.GetHp(), initial_hp - 15);
  EXPECT_EQ(dead.GetHp(), 0);
  EXPECT_EQ(empty.GetHp(), 0);
  EXPECT_EQ(combat.GetCurrentAp(), 0);
}

TEST(CombatCardIntegrationTest, MultiEffectCardsApplyAllEffectsInOrder) {
  Player player("Knight", 100, kSeed);
  player.TakeDamage(15);
  Goblin first(1, kSeed);
  Goblin second(1, kSeed + 1);
  EmptyEnemy empty(0, kSeed + 2);
  Combat combat(player, {&first, &second, &empty, &empty});

  player.GetDeck().AddCard(CardFactory::CreateLifeDrain());
  combat.StartBattle();
  const int initial_hp = first.GetHp();

  ASSERT_TRUE(combat.UseCard(0, 0));
  EXPECT_EQ(first.GetHp(), initial_hp - 10);
  EXPECT_EQ(player.GetHp(), 95);
  EXPECT_EQ(combat.GetCurrentAp(), 1);

  Player basher("Knight", 100, kSeed);
  Goblin target(1, kSeed);
  Combat bash_combat(basher, {&target, &empty, &empty, &empty});
  basher.GetDeck().AddCard(CardFactory::CreateShieldBash());
  bash_combat.StartBattle();
  ASSERT_TRUE(bash_combat.UseCard(0, 0));
  EXPECT_EQ(target.GetHp(), initial_hp - 10);
  EXPECT_EQ(basher.GetShield(), 12);

  Player fury_player("Knight", 100, kSeed);
  Goblin a(1, kSeed);
  Goblin b(1, kSeed + 1);
  Combat fury_combat(fury_player, {&a, &b, &empty, &empty});
  fury_player.GetDeck().AddCard(CardFactory::CreateDragonsFury());
  fury_combat.StartBattle();
  // Dragon's Fury costs 5, so bank one extra point before the handover.
  fury_combat.AddNextAp(1);
  fury_combat.EndRound();
  ASSERT_TRUE(fury_combat.UseCard(0, -1));
  EXPECT_EQ(a.GetHp(), initial_hp - 26);
  EXPECT_EQ(b.GetHp(), initial_hp - 26);
  EXPECT_EQ(fury_player.GetShield(), 20);
  EXPECT_EQ(fury_combat.GetCurrentAp(), 2);
}

TEST(CombatCardIntegrationTest, InvalidTargetRejectsWithoutSpendingApOrCard) {
  Player player("Knight", 100, kSeed);
  player.TakeDamage(10);
  Goblin alive(1, kSeed);
  Goblin dead(1, kSeed + 1);
  dead.TakeDamage(100);
  EmptyEnemy empty(0, kSeed + 2);
  Combat combat(player, {&alive, &dead, &empty, &empty});

  player.GetDeck().AddCard(CardFactory::CreateLifeDrain());
  combat.StartBattle();
  const int initial_hp = alive.GetHp();

  for (int bad_slot : {-1, 1, 2}) {
    EXPECT_FALSE(combat.UseCard(0, bad_slot));
    EXPECT_EQ(alive.GetHp(), initial_hp);
    EXPECT_EQ(player.GetHp(), 90);
    EXPECT_EQ(combat.GetCurrentAp(), 3);
    EXPECT_EQ(player.GetDeck().GetHand().size(), 1U);
  }
}

TEST(CombatCardIntegrationTest, PreservesCompatibilityWithEnemySkillCards) {
  Player player("Knight", 100, kSeed);
  Goblin enemy(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  Combat combat(player, {&enemy, &empty, &empty, &empty});

  for (const Card& card : CardFactory::CreateInitialDeck()) {
    player.GetDeck().AddCard(card);
  }
  combat.StartBattle();

  const auto& hand = player.GetDeck().GetHand();
  int strike_idx = -1;
  for (int i = 0; i < static_cast<int>(hand.size()); ++i) {
    if (hand[i].GetName() == "Strike") {
      strike_idx = i;
      break;
    }
  }
  ASSERT_NE(strike_idx, -1);
  const int enemy_hp_before = enemy.GetHp();
  ASSERT_TRUE(combat.UseCard(strike_idx, 0));
  EXPECT_EQ(enemy.GetHp(), enemy_hp_before - 8);

  combat.EndRound();
  // Level 1 goblin always deals 3 damage via DamagePlayerEffect.
  EXPECT_EQ(player.GetHp(), 97);
}

TEST_F(CombatCardLoggingTest, NewCombatStartsWithAnEmptyLog) {
  EXPECT_TRUE(Entries().empty());
}

TEST_F(CombatCardLoggingTest, StrikeLogsActualHpLost) {
  StartWithCard(CardFactory::CreateStrike());

  ASSERT_TRUE(combat_.UseCard(0, 0));

  const auto entries = EffectEntries();
  ASSERT_EQ(entries.size(), 1u);
  ExpectLoggedChange(entries[0], CombatLogEventType::kDamage, "Strike", 8,
                     CombatLogTarget::kEnemy, 0);
}

TEST_F(CombatCardLoggingTest, PartiallyBlockedStrikeLogsHpAndShieldLost) {
  first_.AddShield(2);
  StartWithCard(CardFactory::CreateStrike());

  ASSERT_TRUE(combat_.UseCard(0, 0));

  const auto entries = EffectEntries();
  ASSERT_EQ(entries.size(), 2u);
  ExpectLoggedChange(entries[0], CombatLogEventType::kDamage, "Strike", 6,
                     CombatLogTarget::kEnemy, 0);
  ExpectLoggedChange(entries[1], CombatLogEventType::kShieldLost, "Strike", 2,
                     CombatLogTarget::kEnemy, 0);
}

TEST_F(CombatCardLoggingTest, FullyBlockedStrikeLogsOnlyShieldLost) {
  first_.AddShield(10);
  StartWithCard(CardFactory::CreateStrike());

  ASSERT_TRUE(combat_.UseCard(0, 0));

  const auto entries = EffectEntries();
  ASSERT_EQ(entries.size(), 1u);
  ExpectLoggedChange(entries[0], CombatLogEventType::kShieldLost, "Strike", 8,
                     CombatLogTarget::kEnemy, 0);
}

TEST_F(CombatCardLoggingTest, RecoveryLogsOnlyHpRestored) {
  player_.TakeDamage(2);
  player_.GetDeck().AddCard(CardFactory::CreateRecovery());
  StartWithCard(CardFactory::CreateRecovery());

  ASSERT_TRUE(combat_.UseCard(0, -1));
  ASSERT_TRUE(combat_.UseCard(0, -1));

  const auto entries = EffectEntries();
  ASSERT_EQ(entries.size(), 1u);
  ExpectLoggedChange(entries[0], CombatLogEventType::kHeal, "Recovery", 2,
                     CombatLogTarget::kPlayer);
}

TEST_F(CombatCardLoggingTest, DefendLogsActualShieldGained) {
  player_.AddShield(2);
  StartWithCard(CardFactory::CreateDefend());

  ASSERT_TRUE(combat_.UseCard(0, -1));

  const auto entries = EffectEntries();
  ASSERT_EQ(entries.size(), 1u);
  ExpectLoggedChange(entries[0], CombatLogEventType::kShieldGained, "Defend",
                     10, CombatLogTarget::kPlayer);
}

TEST_F(CombatCardLoggingTest, LifeDrainLogsEffectsInExecutionOrder) {
  player_.TakeDamage(15);
  StartWithCard(CardFactory::CreateLifeDrain());

  ASSERT_TRUE(combat_.UseCard(0, 0));

  const auto entries = EffectEntries();
  ASSERT_EQ(entries.size(), 2u);
  ExpectLoggedChange(entries[0], CombatLogEventType::kDamage, "Life Drain", 10,
                     CombatLogTarget::kEnemy, 0);
  ExpectLoggedChange(entries[1], CombatLogEventType::kHeal, "Life Drain", 10,
                     CombatLogTarget::kPlayer);
}

TEST_F(CombatCardLoggingTest, WhirlwindLogsEachOccupiedEnemySlot) {
  StartWithCard(CardFactory::CreateWhirlwind());

  ASSERT_TRUE(combat_.UseCard(0, -1));

  const auto entries = EffectEntries();
  ASSERT_EQ(entries.size(), 2u);
  ExpectLoggedChange(entries[0], CombatLogEventType::kDamage, "Whirlwind", 5,
                     CombatLogTarget::kEnemy, 0);
  ExpectLoggedChange(entries[1], CombatLogEventType::kDamage, "Whirlwind", 5,
                     CombatLogTarget::kEnemy, 3);
}

TEST_F(CombatCardLoggingTest, LethalStrikeLogsActualDamageAndDefeatOnce) {
  first_.TakeDamage(first_.GetHp() - 2);
  player_.GetDeck().AddCard(CardFactory::CreateStrike());
  StartWithCard(CardFactory::CreateStrike());

  ASSERT_TRUE(combat_.UseCard(0, 0));
  EXPECT_FALSE(first_.IsAlive());
  EXPECT_FALSE(combat_.UseCard(0, 0));
  ASSERT_TRUE(combat_.UseCard(0, 3));

  const auto entries = EffectEntries();
  ASSERT_EQ(entries.size(), 3u);
  ExpectLoggedChange(entries[0], CombatLogEventType::kDamage, "Strike", 2,
                     CombatLogTarget::kEnemy, 0);
  ExpectLoggedChange(entries[1], CombatLogEventType::kEnemyDefeated, "Strike",
                     0, CombatLogTarget::kEnemy, 0);
  ExpectLoggedChange(entries[2], CombatLogEventType::kDamage, "Strike", 8,
                     CombatLogTarget::kEnemy, 3);
}

TEST_F(CombatCardLoggingTest, RejectedPlaysLeaveTheLogUnchanged) {
  StartWithCard(CardFactory::CreateStrike());
  const auto count = Entries().size();

  EXPECT_FALSE(combat_.UseCard(-1, 0));
  EXPECT_FALSE(combat_.UseCard(0, -1));
  EXPECT_FALSE(combat_.UseCard(0, 1));
  EXPECT_FALSE(combat_.UseCard(0, Combat::kMaxEnemySlots));

  EXPECT_EQ(Entries().size(), count);
  EXPECT_TRUE(EntriesWithoutRoundMarkers(combat_).empty());
}

TEST_F(CombatCardLoggingTest, StartBattleClearsThePreviousLog) {
  StartWithCard(CardFactory::CreateDefend());
  ASSERT_TRUE(combat_.UseCard(0, -1));
  ASSERT_FALSE(Entries().empty());

  combat_.StartBattle();

  EXPECT_TRUE(EntriesWithoutRoundMarkers(combat_).empty());
}

TEST_F(CombatPlayerActionLoggingTest, LogsCardPlayedBeforeAllLifeDrainEffects) {
  player_.TakeDamage(15);
  StartWithCard(CardFactory::CreateLifeDrain());

  ASSERT_TRUE(combat_.UseCard(0, 0));

  const auto entries = EntriesWithoutRoundMarkers(combat_);
  ASSERT_EQ(entries.size(), 3u);
  ExpectLoggedAction(entries[0], CombatLogEventType::kCardPlayed, "Life Drain",
                     CombatLogSource::kPlayer);
  ExpectLoggedChange(entries[1], CombatLogEventType::kDamage, "Life Drain", 10,
                     CombatLogTarget::kEnemy, 0);
  ExpectLoggedSource(entries[1], CombatLogSource::kPlayer);
  ExpectLoggedChange(entries[2], CombatLogEventType::kHeal, "Life Drain", 10,
                     CombatLogTarget::kPlayer);
  ExpectLoggedSource(entries[2], CombatLogSource::kPlayer);
}

TEST_F(CombatPlayerActionLoggingTest, FullHealthRecoveryStillLogsCardPlayed) {
  StartWithCard(CardFactory::CreateRecovery());

  ASSERT_TRUE(combat_.UseCard(0, -1));

  const auto entries = EntriesWithoutRoundMarkers(combat_);
  ASSERT_EQ(entries.size(), 1u);
  ExpectLoggedAction(entries[0], CombatLogEventType::kCardPlayed, "Recovery",
                     CombatLogSource::kPlayer);
}

TEST_F(CombatPlayerActionLoggingTest, StateChangeIdentifiesPlayerAsSource) {
  StartWithCard(CardFactory::CreateStrike());

  ASSERT_TRUE(combat_.UseCard(0, 0));

  const auto entries = EffectEntries();
  ASSERT_EQ(entries.size(), 1u);
  ExpectLoggedSource(entries[0], CombatLogSource::kPlayer);
}

TEST_F(CombatPlayerActionLoggingTest, RejectedPlayDoesNotAppendToExistingLog) {
  StartWithCard(CardFactory::CreateStrike());
  ASSERT_TRUE(combat_.UseCard(0, 0));
  const auto count = Entries().size();
  ASSERT_FALSE(EntriesWithoutRoundMarkers(combat_).empty());

  EXPECT_FALSE(combat_.UseCard(0, 0));

  EXPECT_EQ(Entries().size(), count);
}

TEST(CombatEnemyActionLoggingTest, GoblinAttackLogsActualHpAndShieldLost) {
  Player player("Knight", 100, kSeed);
  player.AddShield(2);
  Goblin goblin(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  Combat combat(player, {&empty, &empty, &goblin, &empty});
  combat.StartBattle();

  combat.EndRound();

  EXPECT_EQ(player.GetHp(), 99);
  const auto entries = EntriesWithoutRoundMarkers(combat);
  ASSERT_EQ(entries.size(), 3u);
  ExpectLoggedAction(entries[0], CombatLogEventType::kEnemyAction, "Goblin hit",
                     CombatLogSource::kEnemy, 2);
  ExpectLoggedChange(entries[1], CombatLogEventType::kDamage, "Goblin hit", 1,
                     CombatLogTarget::kPlayer);
  ExpectLoggedSource(entries[1], CombatLogSource::kEnemy, 2);
  ExpectLoggedChange(entries[2], CombatLogEventType::kShieldLost, "Goblin hit",
                     2, CombatLogTarget::kPlayer);
  ExpectLoggedSource(entries[2], CombatLogSource::kEnemy, 2);
}

TEST(CombatEnemyActionLoggingTest, GiantDefendLogsShieldGainedByTheEffect) {
  Player player("Knight", 100, kSeed);
  EnemyWithFixedSkill giant(EnemyType::kGiantBaby, EnemySkill::kGiantDefendLv1);
  giant.AddShield(5);
  EmptyEnemy empty(0, kSeed + 1);
  Combat combat(player, {&empty, &giant, &empty, &empty});
  combat.StartBattle();

  combat.EndRound();

  EXPECT_EQ(giant.GetShield(), 12);
  const auto entries = EntriesWithoutRoundMarkers(combat);
  ASSERT_EQ(entries.size(), 2u);
  ExpectLoggedAction(entries[0], CombatLogEventType::kEnemyAction,
                     "Giant defend", CombatLogSource::kEnemy, 1);
  ExpectLoggedChange(entries[1], CombatLogEventType::kShieldGained,
                     "Giant defend", 12, CombatLogTarget::kEnemy, 1);
  ExpectLoggedSource(entries[1], CombatLogSource::kEnemy, 1);
}

TEST(CombatEnemyActionLoggingTest, LogsEnemiesInOrderAndCreditsHealToCaster) {
  Player player("Knight", 100, kSeed);
  Goblin goblin(1, kSeed);
  goblin.TakeDamage(2);
  EnemyWithFixedSkill shaman(EnemyType::kShaman, EnemySkill::kShamanHealAllLv1);
  EmptyEnemy empty(0, kSeed + 1);
  Combat combat(player, {&goblin, &empty, &empty, &shaman});
  combat.StartBattle();

  combat.EndRound();

  EXPECT_EQ(player.GetHp(), 97);
  EXPECT_EQ(goblin.GetHp(), goblin.GetMaxHp());
  const auto entries = EntriesWithoutRoundMarkers(combat);
  ASSERT_EQ(entries.size(), 4u);
  ExpectLoggedAction(entries[0], CombatLogEventType::kEnemyAction, "Goblin hit",
                     CombatLogSource::kEnemy, 0);
  ExpectLoggedChange(entries[1], CombatLogEventType::kDamage, "Goblin hit", 3,
                     CombatLogTarget::kPlayer);
  ExpectLoggedSource(entries[1], CombatLogSource::kEnemy, 0);
  ExpectLoggedAction(entries[2], CombatLogEventType::kEnemyAction,
                     "Shaman heal all", CombatLogSource::kEnemy, 3);
  ExpectLoggedChange(entries[3], CombatLogEventType::kHeal, "Shaman heal all",
                     2, CombatLogTarget::kEnemy, 0);
  ExpectLoggedSource(entries[3], CombatLogSource::kEnemy, 3);
}

TEST(CombatEnemyActionLoggingTest, SkipsDefeatedAndEmptySlots) {
  Player player("Knight", 100, kSeed);
  Goblin goblin(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  Combat combat(player, {&empty, &goblin, &empty, &empty});
  combat.StartBattle();
  ASSERT_EQ(combat.GetNextAct(1), EnemySkill::kGoblinHitLv1);
  goblin.TakeDamage(goblin.GetHp());

  combat.EndRound();

  EXPECT_EQ(player.GetHp(), 100);
  EXPECT_TRUE(EntriesWithoutRoundMarkers(combat).empty());
}

TEST_F(CombatRoundLoggingTest, StartBattleReplacesLogWithRoundOne) {
  StartWithCard(CardFactory::CreateDefend());
  ASSERT_TRUE(combat_.UseCard(0, -1));
  combat_.EndRound();
  ASSERT_FALSE(EntriesWithoutRoundMarkers(combat_).empty());

  combat_.StartBattle();

  ASSERT_EQ(Entries().size(), 1u);
  ExpectLoggedAction(Entries()[0], CombatLogEventType::kRoundStarted, "",
                     CombatLogSource::kNone);
  EXPECT_EQ(Entries()[0].round_number, 1);
}

TEST_F(CombatRoundLoggingTest, PlayerAndEnemyActionsAndEffectsUseCurrentRound) {
  StartWithCard(CardFactory::CreateStrike());
  ASSERT_TRUE(combat_.UseCard(0, 0));
  combat_.EndRound();
  ASSERT_TRUE(combat_.UseCard(0, 0));

  const auto entries = EntriesWithoutRoundMarkers(combat_);
  ASSERT_EQ(entries.size(), 8u);
  const std::vector<CombatLogEventType> types = {
      CombatLogEventType::kCardPlayed,  CombatLogEventType::kDamage,
      CombatLogEventType::kEnemyAction, CombatLogEventType::kDamage,
      CombatLogEventType::kEnemyAction, CombatLogEventType::kDamage,
      CombatLogEventType::kCardPlayed,  CombatLogEventType::kDamage};
  const std::vector<int> rounds = {1, 1, 1, 1, 1, 1, 2, 2};
  for (std::size_t i = 0; i < entries.size(); ++i) {
    EXPECT_EQ(entries[i].type, types[i]);
    EXPECT_EQ(entries[i].round_number, rounds[i]);
  }
  ASSERT_EQ(Entries().size(), 10u);
  EXPECT_EQ(Entries()[0].type, CombatLogEventType::kRoundStarted);
  EXPECT_EQ(Entries()[0].round_number, 1);
  EXPECT_EQ(Entries()[7].type, CombatLogEventType::kRoundStarted);
  EXPECT_EQ(Entries()[7].round_number, 2);
}
