#include "game/game.h"

#include <cstdint>

#include "combat/combat.h"
#include "enemy/enemy.h"
#include "game/difficulty.h"
#include "gtest/gtest.h"
#include "level/level.h"
#include "map/floor_map.h"

namespace {

constexpr uint32_t kSeed = 2024;

int FirstLivingEnemy(const Combat& combat) {
  for (int slot = 0; slot < Combat::kMaxEnemySlots; ++slot) {
    if (combat.GetEnemy(slot)->IsAlive()) {
      return slot;
    }
  }
  return -1;
}

}  // namespace

TEST(GameTest, NewRunStartsAtTheStartOfFloorOne) {
  Game game(Difficulty::kSimple, kSeed);

  EXPECT_EQ(game.GetFloor(), 1);
  EXPECT_EQ(game.GetCurrentLevel()->GetId(), FloorMap::kStartId);
  EXPECT_EQ(game.GetCombat(), nullptr);
  EXPECT_EQ(game.GetBattleResult(), BattleResult::kNone);
}

TEST(GameTest, HarderDifficultyGivesLessHp) {
  Game simple(Difficulty::kSimple, kSeed);
  Game normal(Difficulty::kNormal, kSeed);
  Game hard(Difficulty::kHard, kSeed);

  EXPECT_GT(simple.GetPlayer().GetMaxHp(), normal.GetPlayer().GetMaxHp());
  EXPECT_GT(normal.GetPlayer().GetMaxHp(), hard.GetPlayer().GetMaxHp());
  EXPECT_EQ(hard.GetDifficulty(), Difficulty::kHard);
}

TEST(GameTest, SameSeedBuildsTheSameMap) {
  Game first(Difficulty::kSimple, kSeed);
  Game second(Difficulty::kSimple, kSeed);

  EXPECT_EQ(first.GetMap().GetAvailablePaths(),
            second.GetMap().GetAvailablePaths());
  for (int id = 0; id <= FloorMap::kBossId; ++id) {
    const Level* a = first.GetMap().GetLevel(id);
    const Level* b = second.GetMap().GetLevel(id);
    ASSERT_EQ(a == nullptr, b == nullptr);
    if (a != nullptr) {
      EXPECT_EQ(a->GetType(), b->GetType());
    }
  }
}

TEST(GameTest, UnreachableLevelIsRejected) {
  Game game(Difficulty::kSimple, kSeed);

  EXPECT_FALSE(game.EnterLevel(FloorMap::kBossId));
  EXPECT_EQ(game.GetCurrentLevel()->GetId(), FloorMap::kStartId);
}

TEST(GameTest, FirstColumnLevelStartsABattle) {
  Game game(Difficulty::kSimple, kSeed);

  ASSERT_TRUE(game.EnterLevel(game.GetMap().GetAvailablePaths().front()));

  ASSERT_NE(game.GetCombat(), nullptr);
  EXPECT_EQ(game.GetBattleResult(), BattleResult::kOngoing);
  EXPECT_FALSE(game.IsBossBattle());
  EXPECT_EQ(game.GetCombat()->GetCurrentAp(), Combat::kDefaultApPerTurn);
  EXPECT_NE(FirstLivingEnemy(*game.GetCombat()), -1);
}

TEST(GameTest, CannotLeaveAnUnfinishedBattle) {
  Game game(Difficulty::kSimple, kSeed);
  ASSERT_TRUE(game.EnterLevel(game.GetMap().GetAvailablePaths().front()));
  const int here = game.GetCurrentLevel()->GetId();

  for (int id : game.GetMap().GetAvailablePaths()) {
    EXPECT_FALSE(game.EnterLevel(id));
  }
  EXPECT_EQ(game.GetCurrentLevel()->GetId(), here);
}

TEST(GameTest, BattleActionsFailOutsideABattle) {
  Game game(Difficulty::kSimple, kSeed);

  EXPECT_FALSE(game.PlayCard(0, 0));
  EXPECT_FALSE(game.EndTurn());
}

TEST(GameTest, ShopActionsNeedAShop) {
  Game game(Difficulty::kSimple, kSeed);

  EXPECT_EQ(game.GetShop(), nullptr);
  EXPECT_FALSE(game.PickShopCard(0));
  EXPECT_FALSE(game.BuyHeal());
}

TEST(GameTest, EventChoiceNeedsAnEvent) {
  Game game(Difficulty::kSimple, kSeed);
  EXPECT_FALSE(game.ChooseEventOption(0));
}
