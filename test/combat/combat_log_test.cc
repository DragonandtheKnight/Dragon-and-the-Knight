#include "combat/combat_log.h"

#include <optional>

#include "combat/combat.h"
#include "gtest/gtest.h"

namespace {

void ExpectChange(const CombatLogEntry& entry, CombatLogEventType type,
                  int amount, CombatLogTarget target,
                  std::optional<int> enemy_slot = std::nullopt) {
  EXPECT_EQ(entry.type, type);
  EXPECT_EQ(entry.amount, amount);
  EXPECT_EQ(entry.target, target);
  EXPECT_EQ(entry.enemy_slot, enemy_slot);
}

}  // namespace

TEST(CombatLogTest, StartsEmpty) {
  CombatLog log;

  EXPECT_TRUE(log.GetEntries().empty());
}

TEST(CombatLogTest, ReturnsEntriesInInsertionOrder) {
  CombatLog log;

  log.AddEntry({CombatLogEventType::kCardPlayed, "Strike"});
  log.AddEntry({CombatLogEventType::kEnemyAction, "Claw"});

  const auto& entries = log.GetEntries();
  ASSERT_EQ(entries.size(), 2u);
  EXPECT_EQ(entries[0].type, CombatLogEventType::kCardPlayed);
  EXPECT_EQ(entries[0].action_name, "Strike");
  EXPECT_EQ(entries[0].target, CombatLogTarget::kNone);
  EXPECT_FALSE(entries[0].enemy_slot.has_value());
  EXPECT_EQ(entries[0].source, CombatLogSource::kNone);
  EXPECT_FALSE(entries[0].source_enemy_slot.has_value());
  EXPECT_EQ(entries[0].round_number, 0);
  EXPECT_FALSE(entries[0].buff_remaining_rounds.has_value());
  EXPECT_EQ(entries[1].type, CombatLogEventType::kEnemyAction);
  EXPECT_EQ(entries[1].action_name, "Claw");
}

TEST(CombatLogTest, ClearRemovesAllEntries) {
  CombatLog log;
  log.AddEntry({CombatLogEventType::kCardPlayed, "Strike"});
  log.AddEntry({CombatLogEventType::kEnemyAction, "Claw"});
  ASSERT_EQ(log.GetEntries().size(), 2u);

  log.Clear();

  EXPECT_TRUE(log.GetEntries().empty());
}

TEST(CombatLogTest, CanAddEntryAfterClear) {
  CombatLog log;
  log.AddEntry({CombatLogEventType::kCardPlayed, "Strike"});
  log.Clear();

  log.AddEntry({CombatLogEventType::kEnemyAction, "Claw"});

  const auto& entries = log.GetEntries();
  ASSERT_EQ(entries.size(), 1u);
  EXPECT_EQ(entries[0].type, CombatLogEventType::kEnemyAction);
  EXPECT_EQ(entries[0].action_name, "Claw");
}

TEST(CombatSnapshotComparisonTest, ReportsActualHpLossAndRestoration) {
  Combat::StateSnapshot before;
  before.player = {20, 0, true};
  before.enemy_slots[1] = Combat::CombatantSnapshot{10, 0, true};
  auto after = before;
  after.player.hp = 13;
  after.enemy_slots[1]->hp = 14;

  const auto entries = Combat::CompareSnapshots(before, after);

  ASSERT_EQ(entries.size(), 2u);
  ExpectChange(entries[0], CombatLogEventType::kDamage, 7,
               CombatLogTarget::kPlayer);
  ExpectChange(entries[1], CombatLogEventType::kHeal, 4,
               CombatLogTarget::kEnemy, 1);
}

TEST(CombatSnapshotComparisonTest, ReportsShieldGainAndLossWithoutHpChange) {
  Combat::StateSnapshot before;
  before.player = {20, 3, true};
  before.enemy_slots[2] = Combat::CombatantSnapshot{10, 2, true};
  auto after = before;
  after.player.shield = 1;
  after.enemy_slots[2]->shield = 6;

  const auto entries = Combat::CompareSnapshots(before, after);

  ASSERT_EQ(entries.size(), 2u);
  ExpectChange(entries[0], CombatLogEventType::kShieldLost, 2,
               CombatLogTarget::kPlayer);
  ExpectChange(entries[1], CombatLogEventType::kShieldGained, 4,
               CombatLogTarget::kEnemy, 2);
}

TEST(CombatSnapshotComparisonTest, ReportsEnemyDefeatedOnlyOnAliveToDead) {
  Combat::StateSnapshot before;
  before.enemy_slots[0] = Combat::CombatantSnapshot{0, 0, false};
  before.enemy_slots[2] = Combat::CombatantSnapshot{6, 0, true};
  auto after = before;
  after.enemy_slots[2] = Combat::CombatantSnapshot{0, 0, false};

  const auto entries = Combat::CompareSnapshots(before, after);

  ASSERT_EQ(entries.size(), 2u);
  ExpectChange(entries[0], CombatLogEventType::kDamage, 6,
               CombatLogTarget::kEnemy, 2);
  ExpectChange(entries[1], CombatLogEventType::kEnemyDefeated, 0,
               CombatLogTarget::kEnemy, 2);
  EXPECT_TRUE(Combat::CompareSnapshots(after, after).empty());
}

TEST(CombatSnapshotComparisonTest, UnchangedStateProducesNoEvents) {
  Combat::StateSnapshot snapshot;
  snapshot.player = {20, 3, true};
  snapshot.enemy_slots[1] = Combat::CombatantSnapshot{8, 2, true};

  EXPECT_TRUE(Combat::CompareSnapshots(snapshot, snapshot).empty());
}

TEST(CombatSnapshotComparisonTest, IgnoresEnemySlotsEmptyOnEitherSide) {
  Combat::StateSnapshot before;
  before.player = {20, 0, true};
  before.enemy_slots[0] = Combat::CombatantSnapshot{8, 2, true};
  auto after = before;
  after.enemy_slots[0] = std::nullopt;
  after.enemy_slots[2] = Combat::CombatantSnapshot{7, 1, true};

  EXPECT_TRUE(Combat::CompareSnapshots(before, after).empty());
}

TEST(CombatSnapshotComparisonTest, OrdersChangesByPlayerThenEnemySlotAndField) {
  Combat::StateSnapshot before;
  before.player = {20, 1, true};
  before.enemy_slots[1] = Combat::CombatantSnapshot{10, 4, true};
  before.enemy_slots[3] = Combat::CombatantSnapshot{8, 1, true};
  auto after = before;
  after.player = {25, 3, true};
  after.enemy_slots[1] = Combat::CombatantSnapshot{0, 0, false};
  after.enemy_slots[3] = Combat::CombatantSnapshot{5, 2, true};

  const auto entries = Combat::CompareSnapshots(before, after);

  ASSERT_EQ(entries.size(), 7u);
  ExpectChange(entries[0], CombatLogEventType::kHeal, 5,
               CombatLogTarget::kPlayer);
  ExpectChange(entries[1], CombatLogEventType::kShieldGained, 2,
               CombatLogTarget::kPlayer);
  ExpectChange(entries[2], CombatLogEventType::kDamage, 10,
               CombatLogTarget::kEnemy, 1);
  ExpectChange(entries[3], CombatLogEventType::kShieldLost, 4,
               CombatLogTarget::kEnemy, 1);
  ExpectChange(entries[4], CombatLogEventType::kEnemyDefeated, 0,
               CombatLogTarget::kEnemy, 1);
  ExpectChange(entries[5], CombatLogEventType::kDamage, 3,
               CombatLogTarget::kEnemy, 3);
  ExpectChange(entries[6], CombatLogEventType::kShieldGained, 1,
               CombatLogTarget::kEnemy, 3);
}
