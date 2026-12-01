#include <cstdint>
#include <vector>

#include "card/card.h"
#include "card/card_factory.h"
#include "combat/combat.h"
#include "enemy/empty_enemy.h"
#include "enemy/goblin.h"
#include "gtest/gtest.h"
#include "player/player.h"

namespace {

constexpr std::uint32_t kSeed = 42;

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
