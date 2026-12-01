#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "enemy/enemy_type.h"
#include "game/rng.h"
#include "gtest/gtest.h"
#include "level/level.h"
#include "level/level_type.h"
#include "map/encounter_generator.h"
#include "map/floor_map.h"

class EncounterTestLevel : public Level {
 public:
  using Level::Level;
  void Enter(Player&) override {}
};

namespace {

std::unique_ptr<Level> MakeEncounterLevel(int id, LevelType type,
                                          bool is_final) {
  return std::make_unique<EncounterTestLevel>(id, type, is_final);
}

FloorMap MakeEncounterMap(std::uint32_t seed, int floor) {
  FloorMap map;
  Rng rng(seed);
  map.GenerateMap(MakeEncounterLevel, rng, floor);
  return map;
}

std::vector<int> OrdinaryNodes(const FloorMap& map) {
  std::vector<int> ids;
  for (int column = 0; column < FloorMap::kColumns; ++column) {
    for (int id : map.GetColumn(column)) {
      const Level* level = map.GetLevel(id);
      if (level != nullptr && level->GetType() == LevelType::kCombat &&
          !level->IsFinalLevel()) {
        ids.push_back(id);
      }
    }
  }
  return ids;
}

bool IsHeavy(EnemyType type) {
  switch (type) {
    case EnemyType::kShaman:
    case EnemyType::kShamanLeader:
    case EnemyType::kShamanKing:
    case EnemyType::kGiantBaby:
    case EnemyType::kGiant:
    case EnemyType::kGiantKing:
      return true;
    default:
      return false;
  }
}

bool IsRegular(EnemyType type) {
  return type != EnemyType::kEmpty && type != EnemyType::kDragonBaby &&
         type != EnemyType::kDragonAdult && type != EnemyType::kDragonKing;
}

// The same values as the enemy classes: minions level, heavies level + 1.
int Total(const std::vector<EnemySpec>& encounter) {
  int total = 0;
  for (const EnemySpec& spec : encounter) {
    total += spec.level + (IsHeavy(spec.type) ? 1 : 0);
  }
  return total;
}

int Heavies(const std::vector<EnemySpec>& encounter) {
  int heavies = 0;
  for (const EnemySpec& spec : encounter) {
    heavies += IsHeavy(spec.type);
  }
  return heavies;
}

}  // namespace

TEST(EncounterGeneratorTest, FollowsTheRulesOnEveryFloorAndColumn) {
  const EncounterGenerator generator;
  Rng rng(42);
  for (int floor = 1; floor <= EncounterGenerator::kMaxLevel; ++floor) {
    for (int column = 0; column < FloorMap::kColumns; ++column) {
      for (int i = 0; i < 200; ++i) {
        SCOPED_TRACE(floor);
        SCOPED_TRACE(column);
        const auto encounter = generator.Generate(floor, column, rng);
        ASSERT_GE(encounter.size(), 1u);
        ASSERT_LE(encounter.size(), 3u);
        EXPECT_LE(Heavies(encounter), 1);
        for (std::size_t j = 0; j < encounter.size(); ++j) {
          EXPECT_TRUE(IsRegular(encounter[j].type));
          EXPECT_GE(encounter[j].level, 1);
          EXPECT_LE(encounter[j].level, floor);
          // A heavy leads the group.
          if (j > 0) {
            EXPECT_FALSE(IsHeavy(encounter[j].type));
          }
        }
        if (encounter.size() == 1) {
          EXPECT_TRUE(IsHeavy(encounter[0].type));
          EXPECT_EQ(encounter[0].level, floor);
        }
      }
    }
  }
}

TEST(EncounterGeneratorTest, FloorOneHasTwoOrThreeLevelOneMinions) {
  const EncounterGenerator generator;
  Rng rng(7);
  for (int column = 0; column < FloorMap::kColumns; ++column) {
    for (int i = 0; i < 200; ++i) {
      const auto encounter = generator.Generate(1, column, rng);
      ASSERT_GE(encounter.size(), 2u);
      EXPECT_EQ(Heavies(encounter), 0);
      for (const EnemySpec& spec : encounter) {
        EXPECT_EQ(spec.level, 1);
      }
    }
  }
}

TEST(EncounterGeneratorTest, GroupsMeetTheColumnBudget) {
  const EncounterGenerator generator;
  Rng rng(11);
  // Floor 2, column 0: the budget is 4, so a group adds up to 4 or 5.
  for (int i = 0; i < 300; ++i) {
    const auto encounter = generator.Generate(2, 0, rng);
    if (encounter.size() >= 2) {
      EXPECT_GE(Total(encounter), 4);
      EXPECT_LE(Total(encounter), 5);
    }
  }
}

TEST(EncounterGeneratorTest, EarlyColumnsHaveFewerCrowds) {
  EncounterSettings settings;
  settings.one_weight = 0;
  settings.two_weight = 0;
  settings.three_weight = 100;
  const EncounterGenerator generator(settings);
  Rng rng(5);
  int early = 0;
  int late = 0;
  for (int i = 0; i < 400; ++i) {
    early += generator.Generate(2, 0, rng).size() == 3;
    late += generator.Generate(2, 4, rng).size() == 3;
  }
  EXPECT_EQ(late, 400);
  EXPECT_GT(early, 100);
  EXPECT_LT(early, 300);
}

TEST(EncounterGeneratorTest, BudgetOffsetMakesEncountersHarder) {
  EncounterSettings easy;
  easy.budget_offset = -1;
  EncounterSettings hard;
  hard.budget_offset = 1;
  const EncounterGenerator easy_generator(easy);
  const EncounterGenerator hard_generator(hard);
  Rng easy_rng(3);
  Rng hard_rng(3);
  int easy_total = 0;
  int hard_total = 0;
  for (int i = 0; i < 400; ++i) {
    easy_total += Total(easy_generator.Generate(3, 2, easy_rng));
    hard_total += Total(hard_generator.Generate(3, 2, hard_rng));
  }
  EXPECT_LT(easy_total, hard_total);
}

TEST(EncounterGeneratorTest, RejectsBadInput) {
  EncounterSettings no_groups;
  no_groups.two_weight = 0;
  no_groups.three_weight = 0;
  EXPECT_THROW(EncounterGenerator{no_groups}, std::invalid_argument);

  const EncounterGenerator generator;
  Rng rng(1);
  EXPECT_THROW(generator.Generate(0, 0, rng), std::invalid_argument);
  EXPECT_THROW(generator.Generate(4, 0, rng), std::invalid_argument);
  EXPECT_THROW(generator.Generate(1, -1, rng), std::invalid_argument);
}

TEST(FloorMapEncounterTest, EveryOrdinaryCombatLevelHasAnEncounter) {
  for (std::uint32_t seed = 0; seed < 100; ++seed) {
    for (int floor = 1; floor <= FloorMap::kMaxFloor; ++floor) {
      SCOPED_TRACE(seed);
      SCOPED_TRACE(floor);
      const FloorMap map = MakeEncounterMap(seed, floor);
      const auto ids = OrdinaryNodes(map);
      ASSERT_FALSE(ids.empty());
      for (int id : ids) {
        EXPECT_FALSE(map.GetEncounter(id).empty());
      }
      EXPECT_TRUE(map.GetEncounter(FloorMap::kBossId).empty());
    }
  }
}

TEST(FloorMapEncounterTest, SameSeedAndFloorGiveTheSameEncounters) {
  for (int floor = 1; floor <= FloorMap::kMaxFloor; ++floor) {
    const FloorMap first = MakeEncounterMap(42, floor);
    const FloorMap second = MakeEncounterMap(42, floor);
    for (int id : OrdinaryNodes(first)) {
      const auto& a = first.GetEncounter(id);
      const auto& b = second.GetEncounter(id);
      ASSERT_EQ(a.size(), b.size());
      for (std::size_t i = 0; i < a.size(); ++i) {
        EXPECT_EQ(a[i].type, b[i].type);
        EXPECT_EQ(a[i].level, b[i].level);
      }
    }
  }
}

TEST(FloorMapEncounterTest, RejectsAFloorOutOfRange) {
  FloorMap map;
  Rng rng(1);
  EXPECT_THROW(map.GenerateMap(MakeEncounterLevel, rng, 0),
               std::invalid_argument);
  EXPECT_THROW(map.GenerateMap(MakeEncounterLevel, rng, 4),
               std::invalid_argument);
}
