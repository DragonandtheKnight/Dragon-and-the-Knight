// Planned persistent-effect tests.
#include "card/bleeding_effect.h"

#include <stdexcept>

#include "card/effect_context.h"
#include "card/status_manager.h"
#include "card/target_type.h"
#include "enemy/goblin.h"
#include "gtest/gtest.h"
#include "player/player.h"

TEST(PlannedBleeding, ZeroDirectDamageUsesShieldFirst) {
  Player s("P", 30, 42);
  Goblin t(1, 42);
  t.AddShield(3);
  StatusManager m;
  m.AddBleeding(s, t, 8, 1, 0);
  EXPECT_EQ(t.GetHp(), 30);
  m.OnTurnStart(t);
  EXPECT_EQ(t.GetShield(), 0);
  EXPECT_EQ(t.GetHp(), 25);
}
TEST(PlannedBleeding, FixedSplitKeepsHpAndShieldDamageSeparate) {
  Player s("P", 30, 42);
  Goblin t(1, 42);
  t.AddShield(10);
  StatusManager m;
  m.AddBleeding(s, t, 8, 1, 3);
  m.OnTurnStart(t);
  EXPECT_EQ(t.GetHp(), 27);
  EXPECT_EQ(t.GetShield(), 5);
}
TEST(PlannedBleeding, FullDirectDamagePreservesShieldEvenOnDeath) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  target.TakeDamage(15);
  target.AddShield(10);
  StatusManager manager;
  manager.AddBleeding(source, target, 8, 2, 8);
  EXPECT_EQ(target.GetHp(), 15);
  EXPECT_EQ(target.GetShield(), 10);
  EXPECT_TRUE(manager.OnTurnStart(target));
  EXPECT_EQ(target.GetHp(), 7);
  EXPECT_EQ(target.GetShield(), 10);
  EXPECT_FALSE(manager.OnTurnStart(target));
  EXPECT_FALSE(target.IsAlive());
  EXPECT_EQ(target.GetHp(), 0);
  EXPECT_EQ(target.GetShield(), 10);
  EXPECT_EQ(manager.Count(target), 0u);
}

TEST(PlannedBleeding, EnemyCastWithZeroDirectDamageWaitsForPlayerTurn) {
  Goblin caster(1, 42);
  Player target("P", 30, 43);
  target.AddShield(9);
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_enemy = &caster;
  context.target_player = &target;
  BleedingEffect(5, 1, TargetType::kSingleEnemy, 0).Apply(context);
  EXPECT_EQ(target.GetShield(), 9);
  manager.OnTurnStart(caster);
  EXPECT_EQ(target.GetShield(), 9);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 30);
  EXPECT_EQ(target.GetShield(), 4);
  EXPECT_EQ(manager.Count(target), 0u);
}

TEST(PlannedBleeding, ClonePreservesSplitDurationAndTargetType) {
  Goblin caster(1, 42);
  Player target("P", 40, 43);
  target.AddShield(20);
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_enemy = &caster;
  context.target_player = &target;
  {
    auto bleed = BleedingEffect(10, 3, TargetType::kSingleEnemy, 4).Clone();
    ASSERT_NE(bleed, nullptr);
    EXPECT_EQ(bleed->GetTargetType(), TargetType::kSingleEnemy);
    bleed->Apply(context);
  }
  EXPECT_EQ(target.GetHp(), 40);
  EXPECT_EQ(target.GetShield(), 20);
  EXPECT_EQ(manager.Count(target), 1u);
  for (int tick = 1; tick <= 3; ++tick) {
    manager.OnTurnStart(target);
    EXPECT_EQ(target.GetHp(), 40 - 4 * tick);
    EXPECT_EQ(target.GetShield(), 20 - 6 * tick);
  }
  EXPECT_EQ(manager.Count(target), 0u);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 28);
  EXPECT_EQ(target.GetShield(), 2);
}

TEST(PlannedBleeding, FixedSplitTransfersUnabsorbedDamageToHp) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  target.AddShield(2);
  StatusManager manager;
  manager.AddBleeding(source, target, 8, 2, 3);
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
  manager.AddBleeding(source, target, 3, 2, 1);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 27);
  manager.AddBleeding(source, target, 3, 2, 1);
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

TEST(PlannedBleeding, SourceRecipientAmountAndSplitDistinguishInstances) {
  Player first("A", 30, 42), second("B", 30, 43);
  Goblin target(1, 44), other(1, 45);
  target.AddShield(30);
  other.AddShield(10);
  StatusManager manager;
  manager.AddBleeding(first, target, 4, 2, 1);
  manager.AddBleeding(second, target, 4, 2, 1);
  manager.AddBleeding(first, target, 6, 1, 1);
  manager.AddBleeding(first, target, 4, 1, 2);
  manager.AddBleeding(first, other, 4, 2, 1);
  EXPECT_EQ(manager.Count(target), 4u);
  EXPECT_EQ(manager.Count(other), 1u);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 25);
  EXPECT_EQ(target.GetShield(), 17);
  EXPECT_EQ(manager.Count(target), 2u);
  EXPECT_EQ(other.GetHp(), 30);
  EXPECT_EQ(other.GetShield(), 10);
  manager.OnTurnStart(other);
  EXPECT_EQ(other.GetHp(), 29);
  EXPECT_EQ(other.GetShield(), 7);
  EXPECT_EQ(manager.Count(other), 1u);
  first.TakeDamage(first.GetHp());
  manager.OnDeath(first);
  EXPECT_EQ(manager.Count(target), 1u);
  EXPECT_EQ(manager.Count(other), 0u);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 24);
  EXPECT_EQ(target.GetShield(), 14);
  EXPECT_EQ(manager.Count(target), 0u);
  manager.OnTurnStart(other);
  EXPECT_EQ(other.GetHp(), 29);
  EXPECT_EQ(other.GetShield(), 7);
}

TEST(PlannedBleeding, BothPortionsDamageHpWhenShieldIsZero) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  StatusManager manager;
  manager.AddBleeding(source, target, 6, 2, 2);
  EXPECT_EQ(target.GetHp(), 30);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 24);
  EXPECT_EQ(target.GetShield(), 0);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 18);
  EXPECT_EQ(target.GetShield(), 0);
  EXPECT_EQ(manager.Count(target), 0u);
}

TEST(PlannedBleeding, EffectRejectsDirectHpDamageOutsideTotalDamage) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  target.AddShield(5);
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_player = &source;
  context.target_enemy = &target;
  for (int direct_hp : {-1, 11}) {
    try {
      BleedingEffect(10, 3, TargetType::kSingleEnemy, direct_hp).Apply(context);
    } catch (const std::invalid_argument&) {
    }
    EXPECT_EQ(manager.Count(target), 0u);
    manager.OnTurnStart(target);
    EXPECT_EQ(target.GetHp(), 30);
    EXPECT_EQ(target.GetShield(), 5);
  }
}
