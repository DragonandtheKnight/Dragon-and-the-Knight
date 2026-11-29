// Planned persistent-effect tests.
#include "card/bleeding_effect.h"

#include "card/effect_context.h"
#include "card/status_manager.h"
#include "card/target_type.h"
#include "enemy/goblin.h"
#include "gtest/gtest.h"
#include "player/player.h"

TEST(PlannedBleeding, ExplicitShieldFirst) {
  Player s("P", 30, 42);
  Goblin t(1, 42);
  t.AddShield(3);
  StatusManager m;
  m.AddBleeding(s, t, 8, 1, BleedingMode::kShieldFirst, 0);
  EXPECT_EQ(t.GetHp(), 30);
  m.OnTurnStart(t);
  EXPECT_EQ(t.GetShield(), 0);
  EXPECT_EQ(t.GetHp(), 25);
}
TEST(PlannedBleeding, AssumptionFixedSplitWithSufficientShield) {
  Player s("P", 30, 42);
  Goblin t(1, 42);
  t.AddShield(10);
  StatusManager m;
  m.AddBleeding(s, t, 8, 1, BleedingMode::kFixedSplit, 3);
  m.OnTurnStart(t);
  EXPECT_EQ(t.GetHp(), 27);
  EXPECT_EQ(t.GetShield(), 5);
}
TEST(PlannedBleeding, AssumptionRatioSplitWithEvenDivision) {
  Player s("P", 30, 42);
  Goblin t(1, 42);
  t.AddShield(10);
  StatusManager m;
  m.AddBleeding(s, t, 8, 1, BleedingMode::kRatioSplit, .25);
  m.OnTurnStart(t);
  EXPECT_EQ(t.GetHp(), 28);
  EXPECT_EQ(t.GetShield(), 4);
}

TEST(PlannedBleeding, DefaultEnemyCastUsesShieldFirstOnPlayerTurn) {
  Goblin caster(1, 42);
  Player target("P", 30, 43);
  target.AddShield(9);
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_enemy = &caster;
  context.target_player = &target;
  BleedingEffect(5, 1, TargetType::kSingleEnemy).Apply(context);
  EXPECT_EQ(target.GetShield(), 9);
  manager.OnTurnStart(caster);
  EXPECT_EQ(target.GetShield(), 9);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 30);
  EXPECT_EQ(target.GetShield(), 4);
  EXPECT_EQ(manager.Count(target), 0u);
}

TEST(PlannedBleeding, ClonedRatioRoundsHalfUpUsingTickDamage) {
  Goblin caster(1, 42);
  Player target("P", 40, 43);
  target.AddShield(12);
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_enemy = &caster;
  context.target_player = &target;
  auto bleed = BleedingEffect(5, 2, TargetType::kSingleEnemy,
                              BleedingMode::kRatioSplit, 0.5)
                   .Clone();
  ASSERT_NE(bleed, nullptr);
  EXPECT_EQ(bleed->GetTargetType(), TargetType::kSingleEnemy);
  bleed->Apply(context);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 37);
  EXPECT_EQ(target.GetShield(), 10);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 34);
  EXPECT_EQ(target.GetShield(), 8);
  EXPECT_EQ(manager.Count(target), 0u);
}

TEST(PlannedBleeding, FixedSplitTransfersUnabsorbedDamageToHp) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  target.AddShield(2);
  StatusManager manager;
  manager.AddBleeding(source, target, 8, 2, BleedingMode::kFixedSplit, 3);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetShield(), 0);
  EXPECT_EQ(target.GetHp(), 24);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 16);
  EXPECT_EQ(manager.Count(target), 0u);
}

TEST(PlannedBleeding, IdenticalApplicationsExtendRemainingTicks) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  StatusManager manager;
  manager.AddBleeding(source, target, 3, 2, BleedingMode::kFixedSplit, 1);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 27);
  manager.AddBleeding(source, target, 3, 2, BleedingMode::kFixedSplit, 1);
  EXPECT_EQ(manager.Count(target), 1u);
  EXPECT_EQ(target.GetHp(), 27);
  for (int hp : {24, 21, 18}) {
    manager.OnTurnStart(target);
    EXPECT_EQ(target.GetHp(), hp);
  }
  EXPECT_EQ(manager.Count(target), 0u);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 18);
}

TEST(PlannedBleeding, SourceAmountModeAndSplitParameterDistinguishInstances) {
  Player first("A", 30, 42), second("B", 30, 43);
  Goblin target(1, 44);
  target.AddShield(30);
  StatusManager manager;
  manager.AddBleeding(first, target, 4, 2, BleedingMode::kFixedSplit, 1);
  manager.AddBleeding(second, target, 4, 2, BleedingMode::kFixedSplit, 1);
  manager.AddBleeding(first, target, 6, 1, BleedingMode::kFixedSplit, 1);
  manager.AddBleeding(first, target, 4, 1, BleedingMode::kFixedSplit, 2);
  manager.AddBleeding(first, target, 4, 1, BleedingMode::kRatioSplit, 1);
  EXPECT_EQ(manager.Count(target), 5u);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 21);
  EXPECT_EQ(target.GetShield(), 17);
  EXPECT_EQ(manager.Count(target), 2u);
  first.TakeDamage(first.GetHp());
  manager.OnDeath(first);
  EXPECT_EQ(manager.Count(target), 1u);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 20);
  EXPECT_EQ(target.GetShield(), 14);
  EXPECT_EQ(manager.Count(target), 0u);
}

TEST(PlannedBleeding, RatioRoundsBelowHalfDownAndSpillsPastShield) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  target.AddShield(4);
  StatusManager manager;
  manager.AddBleeding(source, target, 6, 2, BleedingMode::kRatioSplit, 0.4);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 28);
  EXPECT_EQ(target.GetShield(), 0);
  target.AddShield(1);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 23);
  EXPECT_EQ(target.GetShield(), 0);
  EXPECT_EQ(manager.Count(target), 0u);
}
