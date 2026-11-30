// Planned persistent-effect tests.
#include "card/poison_effect.h"

#include "card/effect_context.h"
#include "card/status_manager.h"
#include "card/target_type.h"
#include "enemy/empty_enemy.h"
#include "enemy/goblin.h"
#include "gtest/gtest.h"
#include "player/player.h"

TEST(PlannedPoison, NoImmediateTickThenTargetTurnsIgnoreShieldAndExpire) {
  Player source("P", 30, 42);
  Goblin target(1, 42);
  target.AddShield(10);
  StatusManager m;
  m.AddPoison(source, target, 5, 2);
  EXPECT_EQ(target.GetHp(), 30);
  m.OnTurnStart(source);
  EXPECT_EQ(target.GetHp(), 30);
  m.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 25);
  EXPECT_EQ(target.GetShield(), 10);
  m.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 20);
  m.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 20);
  EXPECT_EQ(m.Count(target), 0u);
}
TEST(PlannedPoison, ReapplicationsKeepIndependentSnapshotsAndTickCounts) {
  Player source("P", 30, 42);
  Goblin target(1, 42);
  StatusManager m;
  m.AddPoison(source, target, 3, 2);
  m.OnTurnStart(target);
  m.AddPoison(source, target, 7, 1);
  EXPECT_EQ(m.Count(target), 2u);
  m.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 17);
  m.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 17);
  EXPECT_EQ(m.Count(target), 0u);
}
TEST(PlannedPoison, EnemyPoisonsPlayer) {
  Goblin source(1, 42);
  Player target("P", 30, 42);
  StatusManager m;
  target.AddShield(8);
  m.AddPoison(source, target, 4, 1);
  m.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 26);
  EXPECT_EQ(target.GetShield(), 8);
}

TEST(PlannedPoison, IdenticalApplicationsRemainSeparate) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  StatusManager manager;
  manager.AddPoison(source, target, 3, 2);
  manager.AddPoison(source, target, 3, 2);
  EXPECT_EQ(manager.Count(target), 2u);
  EXPECT_EQ(target.GetHp(), 30);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 24);
  manager.OnTurnStart(target);
  EXPECT_EQ(target.GetHp(), 18);
  EXPECT_EQ(manager.Count(target), 0u);
}

TEST(PlannedPoison, ClonedGroupEffectRegistersOnlyLivingEnemiesOnce) {
  Player source("P", 30, 42);
  Goblin first(1, 42), second(1, 43), dead(1, 44);
  EmptyEnemy empty(0, 45);
  dead.TakeDamage(dead.GetHp());
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_player = &source;
  context.enemy_targets = {&first, &dead, nullptr, &empty, &second, &first};
  auto poison = PoisonEffect(4, 2, TargetType::kAllEnemies).Clone();
  ASSERT_NE(poison, nullptr);
  EXPECT_EQ(poison->GetTargetType(), TargetType::kAllEnemies);
  poison->Apply(context);
  EXPECT_EQ(manager.Count(dead), 0u);
  EXPECT_EQ(manager.Count(empty), 0u);
  EXPECT_EQ(manager.Count(source), 0u);
  EXPECT_EQ(manager.Count(first), 1u);
  EXPECT_EQ(manager.Count(second), 1u);
  EXPECT_EQ(first.GetHp(), 30);
  manager.OnTurnStart(first);
  EXPECT_EQ(first.GetHp(), 26);
  EXPECT_EQ(second.GetHp(), 30);
  manager.OnTurnStart(first);
  EXPECT_EQ(first.GetHp(), 22);
  EXPECT_EQ(manager.Count(first), 0u);
}

TEST(PlannedPoison, EnemyCastCanKillShieldedPlayerWithoutSpendingShield) {
  Goblin source(1, 42);
  Player target("P", 5, 43);
  target.AddShield(9);
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_enemy = &source;
  context.target_player = &target;
  PoisonEffect(6, 2, TargetType::kSingleEnemy).Apply(context);
  EXPECT_EQ(target.GetHp(), 5);
  EXPECT_FALSE(manager.OnTurnStart(target));
  EXPECT_FALSE(target.IsAlive());
  EXPECT_EQ(target.GetHp(), 0);
  EXPECT_EQ(target.GetShield(), 9);
  EXPECT_EQ(manager.Count(target), 0u);
}
