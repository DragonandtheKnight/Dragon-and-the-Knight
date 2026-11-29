// Planned persistent-effect tests.
#include "card/hot_effect.h"

#include "card/effect_context.h"
#include "card/status_manager.h"
#include "card/target_type.h"
#include "enemy/goblin.h"
#include "gtest/gtest.h"
#include "player/player.h"

TEST(PlannedHot, ThreeTotalTicksIncludeImmediateHealing) {
  Player s("S", 30, 42), t("T", 30, 43);
  t.TakeDamage(20);
  StatusManager m;
  m.AddHot(s, t, 4, 3);
  EXPECT_EQ(t.GetHp(), 14);
  m.OnTurnStart(t);
  EXPECT_EQ(t.GetHp(), 18);
  m.OnTurnStart(t);
  EXPECT_EQ(t.GetHp(), 22);
  m.OnTurnStart(t);
  EXPECT_EQ(t.GetHp(), 22);
  EXPECT_EQ(m.Count(t), 0u);
}
TEST(PlannedHot, OneTotalTickLeavesNoFutureHealing) {
  Player s("S", 30, 42), t("T", 30, 43);
  t.TakeDamage(10);
  StatusManager m;
  m.AddHot(s, t, 4, 1);
  EXPECT_EQ(t.GetHp(), 24);
  EXPECT_EQ(m.Count(t), 0u);
  m.OnTurnStart(t);
  EXPECT_EQ(t.GetHp(), 24);
}
TEST(PlannedHot, CannotReviveAndCannotExceedMaxHp) {
  Player s("S", 30, 42), dead("D", 30, 43), alive("A", 30, 44);
  dead.TakeDamage(100);
  alive.TakeDamage(2);
  StatusManager m;
  m.AddHot(s, dead, 5, 2);
  m.AddHot(s, alive, 5, 2);
  m.OnTurnStart(dead);
  m.OnTurnStart(alive);
  EXPECT_EQ(dead.GetHp(), 0);
  EXPECT_FALSE(dead.IsAlive());
  EXPECT_EQ(alive.GetHp(), 30);
}

TEST(PlannedHot, ReapplicationHealsNowAndExtendsOnlyFutureTicks) {
  Player target("P", 50, 42);
  target.TakeDamage(40);
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_player = &target;
  auto heal = HoTEffect(2, 3, TargetType::kSelf).Clone();
  ASSERT_NE(heal, nullptr);
  EXPECT_EQ(heal->GetTargetType(), TargetType::kSelf);
  heal->Apply(context);
  EXPECT_EQ(target.GetHp(), 12);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 14);
  heal->Apply(context);
  EXPECT_EQ(target.GetHp(), 16);
  EXPECT_EQ(manager.Count(target), 1u);
  for (int hp : {18, 20, 22}) {
    manager.OnTurnStart(target);
    EXPECT_EQ(target.GetHp(), hp);
  }
  EXPECT_EQ(manager.Count(target), 0u);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 22);
}

TEST(PlannedHot, DifferentSourcesAndAmountsHaveIndependentDurations) {
  Goblin first(1, 42), second(1, 43), target(1, 44);
  target.TakeDamage(25);
  StatusManager manager;
  manager.AddHot(first, target, 2, 3);
  manager.AddHot(second, target, 2, 2);
  manager.AddHot(first, target, 3, 4);
  EXPECT_EQ(target.GetHp(), 12);
  EXPECT_EQ(manager.Count(target), 3u);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 19);
  EXPECT_EQ(manager.Count(target), 2u);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 24);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 27);
  EXPECT_EQ(manager.Count(target), 0u);
}

TEST(PlannedHot, GroupHealingContinuesOnEachAllysTurnAfterSourceDeath) {
  Goblin source(1, 42), ally(1, 43);
  source.TakeDamage(10);
  ally.TakeDamage(10);
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_enemy = &source;
  context.enemy_targets = {&source, &ally};
  HoTEffect(3, 2, TargetType::kAllAllies).Apply(context);
  EXPECT_EQ(source.GetHp(), 23);
  EXPECT_EQ(ally.GetHp(), 23);
  source.TakeDamage(source.GetHp());
  manager.OnDeath(source);
  EXPECT_EQ(manager.Count(source), 0u);
  EXPECT_EQ(manager.Count(ally), 1u);
  manager.OnTurnStart(ally);
  EXPECT_EQ(ally.GetHp(), 26);
  EXPECT_EQ(manager.Count(ally), 0u);
}

TEST(PlannedHot, SingleAllyHealsOnlyTheSelectedEnemy) {
  Goblin caster(1, 42), ally(1, 43);
  caster.TakeDamage(5);
  ally.TakeDamage(5);
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_enemy = &caster;
  context.target_enemy = &ally;
  HoTEffect(2, 2, TargetType::kSingleAlly).Apply(context);
  EXPECT_EQ(caster.GetHp(), 25);
  EXPECT_EQ(ally.GetHp(), 27);
  manager.OnTurnStart(caster);
  EXPECT_EQ(ally.GetHp(), 27);
  manager.OnTurnStart(ally);
  EXPECT_EQ(ally.GetHp(), 29);
}
