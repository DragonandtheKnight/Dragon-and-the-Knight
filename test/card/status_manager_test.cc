// Planned persistent-effect tests.
#include "card/status_manager.h"

#include <memory>
#include <stdexcept>
#include <vector>

#include "card/card.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "card/effect_context.h"
#include "card/poison_effect.h"
#include "card/target_type.h"
#include "enemy/empty_enemy.h"
#include "enemy/enemy.h"
#include "enemy/goblin.h"
#include "gtest/gtest.h"
#include "player/player.h"

TEST(PlannedStatus, SourceDeathRemovesOnlyItsDotsAcrossTargets) {
  Player a("A", 30, 42), b("B", 30, 43);
  Goblin x(1, 42), y(1, 43);
  StatusManager m;
  m.AddPoison(a, x, 3, 2);
  m.AddPoison(b, x, 5, 2);
  m.AddBleeding(a, y, 4, 2, BleedingMode::kShieldFirst, 0);
  a.TakeDamage(100);
  m.OnDeath(a);
  EXPECT_EQ(m.Count(x), 1u);
  EXPECT_EQ(m.Count(y), 0u);
  m.OnTurnStart(x);
  EXPECT_EQ(x.GetHp(), 25);
}
TEST(PlannedStatus, TargetDeathClearsAllStatuses) {
  Player s("S", 30, 42);
  Goblin t(1, 42);
  StatusManager m;
  m.AddPoison(s, t, 2, 3);
  m.AddHot(s, t, 2, 3);
  t.TakeDamage(100);
  m.OnDeath(t);
  EXPECT_EQ(m.Count(t), 0u);
  m.OnTurnStart(t);
  EXPECT_EQ(t.GetHp(), 0);
}
TEST(PlannedStatus, FifoLethalPoisonStopsLaterBleedAndPreventsAction) {
  Player s("S", 30, 42);
  Goblin t(1, 42);
  t.AddShield(10);
  StatusManager m;
  m.AddPoison(s, t, 30, 1);
  m.AddBleeding(s, t, 5, 1, BleedingMode::kShieldFirst, 0);
  EXPECT_FALSE(m.OnTurnStart(t));
  EXPECT_EQ(t.GetHp(), 0);
  EXPECT_EQ(t.GetShield(), 10);
  EXPECT_EQ(m.Count(t), 0u);
}
TEST(PlannedStatus, EarlierBleedExecutesBeforeLethalPoison) {
  Player s("S", 30, 42);
  Goblin t(1, 42);
  t.AddShield(10);
  StatusManager m;
  m.AddBleeding(s, t, 5, 1, BleedingMode::kShieldFirst, 0);
  m.AddPoison(s, t, 30, 1);
  EXPECT_FALSE(m.OnTurnStart(t));
  EXPECT_EQ(t.GetShield(), 5);
}
TEST(PlannedStatus, AppliedStatusOutlivesEffect) {
  // Proposal: context.statuses and PoisonEffect(base, count).
  Player s("S", 30, 42);
  Goblin t(1, 42);
  StatusManager m;
  EffectContext c{};
  c.caster_player = &s;
  c.target_enemy = &t;
  c.statuses = &m;
  {
    PoisonEffect effect(4, 2);
    effect.Apply(c);
  }
  m.OnTurnStart(t);
  EXPECT_EQ(t.GetHp(), 26);
}

TEST(PlannedStatus, DestroyingTheCardLeavesItsRegisteredSnapshotAlive) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_player = &source;
  context.target_enemy = &target;
  {
    Card card("Test poison", "", CardRarity::kCommon, CardType::kAttack, 1, 0);
    card.AddEffect(
        std::make_unique<PoisonEffect>(3, 2, TargetType::kSingleEnemy));
    card.ApplyEffect(context);
  }
  EXPECT_EQ(manager.Count(target), 1u);
  EXPECT_TRUE(manager.OnTurnStart(target));
  EXPECT_EQ(target.GetHp(), 27);
  EXPECT_TRUE(manager.OnTurnStart(target));
  EXPECT_EQ(target.GetHp(), 24);
  EXPECT_EQ(manager.Count(target), 0u);
}

TEST(PlannedStatus, DeathClearsAllThreeStatusesOnlyOnTheDeadRecipient) {
  Player source("P", 30, 42);
  Goblin dead(1, 43), living(1, 44);
  StatusManager manager;
  manager.AddPoison(source, dead, 2, 3);
  manager.AddBleeding(source, dead, 2, 3, BleedingMode::kShieldFirst, 0);
  manager.AddHot(source, dead, 2, 3);
  manager.AddPoison(source, living, 2, 3);
  ASSERT_EQ(manager.Count(dead), 3u);
  dead.TakeDamage(dead.GetHp());
  manager.OnDeath(dead);
  EXPECT_FALSE(manager.OnTurnStart(dead));
  EXPECT_EQ(manager.Count(dead), 0u);
  EXPECT_EQ(manager.Count(living), 1u);
  EXPECT_TRUE(manager.OnTurnStart(living));
  EXPECT_EQ(living.GetHp(), 28);
}

TEST(PlannedStatus, SkipsDeadAndEmptyRecipientsAtRegistration) {
  Player source("P", 30, 42);
  Goblin dead(1, 43);
  EmptyEnemy empty(0, 44);
  dead.TakeDamage(dead.GetHp());
  StatusManager manager;
  for (Enemy* target : std::vector<Enemy*>{&dead, &empty}) {
    manager.AddPoison(source, *target, 2, 2);
    manager.AddBleeding(source, *target, 2, 2, BleedingMode::kShieldFirst, 0);
    manager.AddHot(source, *target, 2, 2);
    EXPECT_EQ(manager.Count(*target), 0u);
    EXPECT_EQ(target->GetHp(), 0);
  }
}

TEST(PlannedStatus, ExplicitRegistrationSkipsMissingAndWrongSideTargets) {
  Player source("P", 30, 42);
  Goblin legacy(1, 43);
  StatusManager manager;
  EffectContext context;
  context.statuses = &manager;
  context.caster_player = &source;
  context.target = &legacy;
  PoisonEffect poison(4, 2, TargetType::kSingleEnemy);
  poison.Apply(context);
  context.target_player = &source;
  poison.Apply(context);
  EXPECT_EQ(manager.Count(source), 0u);
  EXPECT_EQ(manager.Count(legacy), 0u);
}

TEST(PlannedStatus, RejectsInvalidPoisonAmountOrDuration) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  target.TakeDamage(10);
  StatusManager manager;
  for (int invalid : {0, -1}) {
    try {
      manager.AddPoison(source, target, invalid, 2);
    } catch (const std::invalid_argument&) {
      // Either rejection style must leave the recipient unchanged.
    }
    EXPECT_EQ(manager.Count(target), 0u);
    try {
      manager.AddPoison(source, target, 3, invalid);
    } catch (const std::invalid_argument&) {
    }
    EXPECT_EQ(manager.Count(target), 0u);
    EXPECT_EQ(target.GetHp(), 20);
  }
}

TEST(PlannedStatus, RejectsInvalidHotAmountOrDuration) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  target.TakeDamage(10);
  StatusManager manager;
  for (int invalid : {0, -1}) {
    try {
      manager.AddHot(source, target, invalid, 2);
    } catch (const std::invalid_argument&) {
      // Either rejection style must leave the recipient unchanged.
    }
    EXPECT_EQ(manager.Count(target), 0u);
    try {
      manager.AddHot(source, target, 3, invalid);
    } catch (const std::invalid_argument&) {
    }
    EXPECT_EQ(manager.Count(target), 0u);
    EXPECT_EQ(target.GetHp(), 20);
  }
}

TEST(PlannedStatus, RejectsInvalidBleedingAmountOrDuration) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  target.TakeDamage(10);
  StatusManager manager;
  for (int invalid : {0, -1}) {
    try {
      manager.AddBleeding(source, target, invalid, 2,
                          BleedingMode::kShieldFirst, 0);
    } catch (const std::invalid_argument&) {
      // Either rejection style must leave the recipient unchanged.
    }
    EXPECT_EQ(manager.Count(target), 0u);
    try {
      manager.AddBleeding(source, target, 3, invalid,
                          BleedingMode::kShieldFirst, 0);
    } catch (const std::invalid_argument&) {
    }
    EXPECT_EQ(manager.Count(target), 0u);
    EXPECT_EQ(target.GetHp(), 20);
  }
}

TEST(PlannedStatus, RejectsOutOfRangeSplitParameters) {
  Player source("P", 30, 42);
  Goblin target(1, 43);
  StatusManager manager;
  for (double ratio : {-0.25, 1.25}) {
    try {
      manager.AddBleeding(source, target, 4, 2, BleedingMode::kRatioSplit,
                          ratio);
    } catch (const std::invalid_argument&) {
    }
    EXPECT_EQ(manager.Count(target), 0u);
  }
  for (int direct_hp : {-1, 5}) {
    try {
      manager.AddBleeding(source, target, 4, 2, BleedingMode::kFixedSplit,
                          direct_hp);
    } catch (const std::invalid_argument&) {
    }
    EXPECT_EQ(manager.Count(target), 0u);
  }
}
