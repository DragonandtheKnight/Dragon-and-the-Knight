#include "game/game.h"

#include <cstddef>
#include <cstdint>
#include <set>
#include <string>

#include "card/card.h"
#include "card/card_type.h"
#include "combat/combat.h"
#include "enemy/enemy.h"
#include "game/difficulty.h"
#include "gtest/gtest.h"
#include "level/level.h"
#include "level/level_type.h"
#include "level/shop.h"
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

void WinCurrentBattle(Game& game) {
  ASSERT_NE(game.GetCombat(), nullptr);
  const Combat& combat = *game.GetCombat();
  const int target = FirstLivingEnemy(combat);
  ASSERT_GE(target, 0);

  const auto& hand = game.GetPlayer().GetDeck().GetHand();
  int strike = 0;
  while (strike < static_cast<int>(hand.size()) &&
         hand[strike].GetType() != CardType::kAttack) {
    ++strike;
  }
  ASSERT_LT(strike, static_cast<int>(hand.size()));
  // Put the fight one Strike from victory, then use the actual player card.
  for (int slot = 0; slot < Combat::kMaxEnemySlots; ++slot) {
    Enemy* enemy = combat.GetEnemy(slot);
    if (enemy->IsAlive()) {
      enemy->ClearShield();
      enemy->TakeDamage(enemy->GetHp() - (slot == target ? 1 : 0));
    }
  }
  EXPECT_TRUE(game.GetLootCards().empty());
  ASSERT_TRUE(game.PlayCard(strike, target));
  ASSERT_EQ(game.GetBattleResult(), BattleResult::kWon);
}

}  // namespace

TEST(GameTest, NewRunStartsAtTheStartOfFloorOne) {
  Game game(Difficulty::kSimple, kSeed);

  EXPECT_EQ(game.GetFloor(), 1);
  EXPECT_EQ(game.GetCurrentLevel()->GetId(), FloorMap::kStartId);
  EXPECT_EQ(game.GetCombat(), nullptr);
  EXPECT_EQ(game.GetBattleResult(), BattleResult::kNone);
}

TEST(GameTest, NewRunHasFourStrikesAndFourDefends) {
  Game game(Difficulty::kSimple, kSeed);

  int strikes = 0;
  int defends = 0;
  const auto& cards = game.GetPlayer().GetDeck().GetCards();
  ASSERT_EQ(cards.size(), 8u);
  for (const Card& card : cards) {
    strikes += card.GetName() == "Strike";
    defends += card.GetName() == "Defend";
  }
  EXPECT_EQ(strikes, 4);
  EXPECT_EQ(defends, 4);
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
  EXPECT_EQ(game.GetPlayer().GetDeck().GetHand().size(), Combat::kHandSize);
}

TEST(GameTest, WinningOffersThreeDistinctCardsAndAllowsAnExchange) {
  Game game(Difficulty::kSimple, kSeed);
  ASSERT_TRUE(game.EnterLevel(game.GetMap().GetAvailablePaths().front()));
  ASSERT_NO_FATAL_FAILURE(WinCurrentBattle(game));

  const auto& rewards = game.GetLootCards();
  ASSERT_EQ(rewards.size(), 3u);
  std::set<std::string> names;
  for (const Card& card : rewards) {
    EXPECT_TRUE(names.insert(card.GetName()).second);
    EXPECT_NE(card.GetName(), "Strike");
    EXPECT_NE(card.GetName(), "Defend");
  }
  const std::string picked = rewards.front().GetName();
  ASSERT_TRUE(game.PickLootCard(0));
  ASSERT_TRUE(game.ConfirmExchange(0));
  const auto& deck = game.GetPlayer().GetDeck().GetCards();
  ASSERT_EQ(deck.size(), 8u);
  EXPECT_EQ(deck.back().GetName(), picked);
  EXPECT_TRUE(game.GetLootCards().empty());
}

TEST(GameTest, FinishingBossLootRestoresFullHealthOnEveryFloor) {
  Game game(Difficulty::kSimple, kSeed);
  const Player& player = game.GetPlayer();

  for (int floor = 1; floor <= Game::kFloors; ++floor) {
    SCOPED_TRACE(floor);
    EXPECT_EQ(game.GetFloor(), floor);

    // The highest available node is on the next column, or the boss.
    for (int column = 0; column < FloorMap::kColumns; ++column) {
      const auto paths = game.GetMap().GetAvailablePaths();
      ASSERT_FALSE(paths.empty());
      ASSERT_TRUE(game.EnterLevel(paths.back()));
      if (game.GetCombat() != nullptr) {
        ASSERT_NO_FATAL_FAILURE(WinCurrentBattle(game));
        game.FinishLoot();
      }
    }

    ASSERT_TRUE(game.EnterLevel(FloorMap::kBossId));
    ASSERT_TRUE(game.IsBossBattle());
    // A dragon may fly first, in which case it attacks on the next turn.
    for (int i = 0; i < 2 && player.GetHp() == player.GetMaxHp(); ++i) {
      ASSERT_TRUE(game.EndTurn());
    }
    const int wounded_hp = player.GetHp();
    ASSERT_GT(wounded_hp, 0);
    ASSERT_LT(wounded_hp, player.GetMaxHp());
    game.FinishLoot();
    EXPECT_EQ(player.GetHp(), wounded_hp);

    ASSERT_NO_FATAL_FAILURE(WinCurrentBattle(game));
    EXPECT_EQ(player.GetHp(), wounded_hp);
    game.FinishLoot();
    EXPECT_EQ(player.GetHp(), player.GetMaxHp());

    if (!game.IsFinalFloor()) {
      ASSERT_TRUE(game.NextFloor());
      EXPECT_EQ(player.GetHp(), player.GetMaxHp());
    }
  }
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

TEST(GameTest, GeneratedShopsStockDistinctCardsAtCatalogPrices) {
  int shops = 0;
  // Level types can differ between standard libraries, so inspect several
  // fixed seeds rather than requiring a shop at one particular location.
  for (uint32_t seed = kSeed; seed < kSeed + 8; ++seed) {
    Game game(Difficulty::kSimple, seed);
    for (int id = 1; id < FloorMap::kBossId; ++id) {
      const Level* level = game.GetMap().GetLevel(id);
      if (level == nullptr || level->GetType() != LevelType::kShop) {
        continue;
      }
      ++shops;
      const Shop& shop = static_cast<const Shop&>(*level);
      const auto& cards = shop.GetCards();
      const auto& prices = shop.GetPrices();
      ASSERT_EQ(cards.size(), 4u);
      ASSERT_EQ(cards.size(), prices.size());
      std::set<std::string> names;
      for (std::size_t i = 0; i < cards.size(); ++i) {
        EXPECT_TRUE(names.insert(cards[i].GetName()).second);
        EXPECT_EQ(prices[i], cards[i].GetPrice());
      }
    }
  }
  EXPECT_GT(shops, 0);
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
