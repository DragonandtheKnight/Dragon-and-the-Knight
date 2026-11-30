#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "enemy/enemy.h"
#include "enemy/enemy_type.h"
#include "enemy/giant.h"
#include "enemy/goblin.h"
#include "enemy/shaman.h"
#include "enemy/slime.h"
#include "game/rng.h"
#include "gtest/gtest.h"
#include "level/level.h"
#include "level/level_type.h"
#include "map/floor_map.h"

// Proposed production contract for step 1:
// GenerateMap(factory, rng, floor) accepts floor numbers 1 through 3.
// GetEncounter(id) const returns const vector<EnemySpec>&.
// EnemySpec is a value: {EnemyType type; int level;}, with no combat state.
// With one-based c and f, the inclusive budget is [c + 2*f, c + 2*f + 2].
// Existing two-argument GenerateMap callers remain supported.
class EncounterTestLevel : public Level {
 public:
  using Level::Level;
  void Enter(Player&) override {}
};

static std::unique_ptr<Level> MakeEncounterLevel(int id, LevelType type,
                                               bool is_final) {
  return std::make_unique<EncounterTestLevel>(id, type, is_final);
}

static FloorMap MakeEncounterMap(std::uint32_t seed, int floor) {
  FloorMap map;
  Rng rng(seed);
  map.GenerateMap(MakeEncounterLevel, rng, floor);
  return map;
}

static std::vector<int> OrdinaryNodes(const FloorMap& map) {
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

// Test-only oracle: read difficulty from existing concrete enemy classes.
// EnemyType identifies a level-specific variant; check consistency too.
static std::unique_ptr<Enemy> MakeOracleEnemy(EnemyType type, int level) {
  switch (type) {
    case EnemyType::kSlime:
    case EnemyType::kSlimeHuge:
    case EnemyType::kSlimeKing:
      return std::make_unique<Slime>(level, 0);
    case EnemyType::kGoblin:
    case EnemyType::kGoblinCaptain:
    case EnemyType::kGoblinKing:
      return std::make_unique<Goblin>(level, 0);
    case EnemyType::kGiantBaby:
    case EnemyType::kGiant:
    case EnemyType::kGiantKing:
      return std::make_unique<Giant>(level, 0);
    case EnemyType::kShaman:
    case EnemyType::kShamanLeader:
    case EnemyType::kShamanKing:
      return std::make_unique<Shaman>(level, 0);
    default:
      return nullptr;
  }
}

// Compare ordered configuration values, not mutable combat objects.
using EnemySnapshot = std::pair<EnemyType, int>;

static std::vector<EnemySnapshot> Snapshot(const FloorMap& map, int id) {
  std::vector<EnemySnapshot> roster;
  for (const auto& spec : map.GetEncounter(id)) {
    roster.emplace_back(spec.type, spec.level);
  }
  return roster;
}

TEST(FloorMapEncounterTest, OrdinaryNodesHaveTwoToFourEnemies) {
  const FloorMap map = MakeEncounterMap(42, 1);
  const auto ids = OrdinaryNodes(map);
  ASSERT_FALSE(ids.empty());
  for (int id : ids) {
    SCOPED_TRACE(id);
    const auto& enemies = map.GetEncounter(id);
    EXPECT_GE(enemies.size(), 2u);
    EXPECT_LE(enemies.size(), 4u);
  }
}

TEST(FloorMapEncounterTest, DifficultyUsesOneBasedColumnAndFloor) {
  for (int floor = 1; floor <= 3; ++floor) {
    SCOPED_TRACE(floor);
    const FloorMap map = MakeEncounterMap(42, floor);
    for (int id : OrdinaryNodes(map)) {
      SCOPED_TRACE(id);
      int total = 0;
      for (const auto& spec : map.GetEncounter(id)) {
        ASSERT_GE(spec.level, 1);
        ASSERT_LE(spec.level, 3);
        const auto enemy = MakeOracleEnemy(spec.type, spec.level);
        ASSERT_NE(enemy, nullptr);
        EXPECT_EQ(enemy->GetName(), spec.type);
        total += enemy->GetDifficulty();
      }
      const int column = FloorMap::ColumnOf(id) + 1;
      EXPECT_GE(total, column + 2 * floor);
      EXPECT_LE(total, column + 2 * floor + 2);
    }
  }
}

TEST(FloorMapEncounterTest, OrdinaryNodesExcludeEveryDragonVariant) {
  for (int floor = 1; floor <= 3; ++floor) {
    const FloorMap map = MakeEncounterMap(7, floor);
    for (int id : OrdinaryNodes(map)) {
      SCOPED_TRACE(id);
      for (const auto& spec : map.GetEncounter(id)) {
        EXPECT_NE(spec.type, EnemyType::kDragonBaby);
        EXPECT_NE(spec.type, EnemyType::kDragonAdult);
        EXPECT_NE(spec.type, EnemyType::kDragonKing);
      }
    }
  }
}

TEST(FloorMapEncounterTest, SameSeedAndFloorReproduceOrderedRosters) {
  for (int floor = 1; floor <= 3; ++floor) {
    SCOPED_TRACE(floor);
    const FloorMap first = MakeEncounterMap(42, floor);
    // An unrelated generation must not affect reproducibility.
    MakeEncounterMap(99, floor);
    const FloorMap second = MakeEncounterMap(42, floor);
    const auto ids = OrdinaryNodes(first);
    ASSERT_FALSE(ids.empty());
    ASSERT_EQ(ids, OrdinaryNodes(second));
    for (int id : ids) {
      SCOPED_TRACE(id);
      ASSERT_EQ(first.GetEncounter(id).size(), second.GetEncounter(id).size());
      EXPECT_EQ(Snapshot(first, id), Snapshot(second, id));
    }
  }
}

TEST(FloorMapEncounterTest, ThreeHundredSeedsGenerateAllThreeFloors) {
  for (std::uint32_t seed = 0; seed < 300; ++seed) {
    for (int floor = 1; floor <= 3; ++floor) {
      SCOPED_TRACE(seed);
      SCOPED_TRACE(floor);
      FloorMap map;
      Rng rng(seed);
      ASSERT_NO_THROW(map.GenerateMap(MakeEncounterLevel, rng, floor));
      const auto ids = OrdinaryNodes(map);
      ASSERT_EQ(ids.size(), static_cast<std::size_t>(
                                FloorMap::kRows * FloorMap::kColumns -
                                FloorMap::kRemovedLevels));
      for (int id : ids) {
        SCOPED_TRACE(id);
        const auto& enemies = map.GetEncounter(id);
        ASSERT_GE(enemies.size(), 2u);
        ASSERT_LE(enemies.size(), 4u);
        int total = 0;
        for (const auto& spec : enemies) {
          ASSERT_GE(spec.level, 1);
          ASSERT_LE(spec.level, 3);
          const auto enemy = MakeOracleEnemy(spec.type, spec.level);
          ASSERT_NE(enemy, nullptr);
          EXPECT_EQ(enemy->GetName(), spec.type);
          EXPECT_GT(enemy->GetDifficulty(), 0);
          total += enemy->GetDifficulty();
        }
        const int column = FloorMap::ColumnOf(id) + 1;
        EXPECT_GE(total, column + 2 * floor);
        EXPECT_LE(total, column + 2 * floor + 2);
      }
    }
  }
}
