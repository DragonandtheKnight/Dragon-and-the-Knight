#include <algorithm>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

#include "card/block_effect.h"
#include "card/card.h"
#include "card/card_factory.h"
#include "card/card_pool_eligibility.h"
#include "card/card_rarity.h"
#include "card/effect_context.h"
#include "card/target_type.h"
#include "enemy/goblin.h"
#include "gtest/gtest.h"
#include "player/player.h"

namespace {

static_assert(
    std::is_same_v<decltype(CardFactory::GetRewardPool()), std::vector<Card>>);
static_assert(
    std::is_same_v<decltype(CardFactory::GetRewardPool(CardRarity::kRare)),
                   std::vector<Card>>);
static_assert(
    std::is_same_v<decltype(CardFactory::GetShopPool()), std::vector<Card>>);
static_assert(
    std::is_same_v<decltype(CardFactory::GetShopPool(CardRarity::kRare)),
                   std::vector<Card>>);

void ExpectRarePool(const std::vector<Card>& cards) {
  std::vector<std::string> names;
  for (const Card& card : cards) {
    names.push_back(card.GetName());
    EXPECT_EQ(card.GetRarity(), CardRarity::kRare);
  }
  std::sort(names.begin(), names.end());
  EXPECT_EQ(names, (std::vector<std::string>{"Life Drain", "Whirlwind"}));
}

void ExpectCatalogCard(const Card& card) {
  SCOPED_TRACE(card.GetName());
  ASSERT_TRUE(card.GetName() == "Life Drain" || card.GetName() == "Whirlwind");
  const bool is_life_drain = card.GetName() == "Life Drain";
  const Card definition = is_life_drain ? CardFactory::CreateLifeDrain()
                                        : CardFactory::CreateWhirlwind();
  EXPECT_EQ(card.GetDescription(), definition.GetDescription());
  EXPECT_EQ(card.GetRarity(), definition.GetRarity());
  EXPECT_EQ(card.GetType(), definition.GetType());
  EXPECT_EQ(card.GetValue(), definition.GetValue());
  EXPECT_EQ(card.GetEffectTargetTypes(), definition.GetEffectTargetTypes());
  EXPECT_EQ(card.GetPrice(), 50);

  Player player("Knight", 30, 42);
  player.TakeDamage(10);
  Goblin target(1, 43), other(1, 44);
  EffectContext context;
  context.caster_player = &player;
  if (is_life_drain) {
    EXPECT_EQ(card.GetCost(), 2);
    context.target_enemy = &target;
    EffectContext heal_context;
    heal_context.caster_player = &player;
    std::vector<EffectContext> contexts{context, heal_context};

    card.ApplyEffect(contexts);

    EXPECT_EQ(target.GetHp(), 25);
    EXPECT_EQ(other.GetHp(), 30);
    EXPECT_EQ(player.GetHp(), 22);
  } else {
    EXPECT_EQ(card.GetCost(), 1);
    context.enemy_targets = {&target, &other};

    card.ApplyEffect(context);

    EXPECT_EQ(target.GetHp(), 27);
    EXPECT_EQ(other.GetHp(), 27);
    EXPECT_EQ(player.GetHp(), 20);
  }
}

void ExpectCompletePool(const std::vector<Card>& cards) {
  ExpectRarePool(cards);
  for (const Card& card : cards) {
    ExpectCatalogCard(card);
  }
}

void ModifyPool(std::vector<Card>& cards) {
  ASSERT_EQ(cards.size(), 2u);
  const auto effect_count = cards.front().GetEffectTargetTypes().size();
  cards.front().AddEffect(std::make_unique<BlockEffect>(1, TargetType::kSelf));
  EXPECT_EQ(cards.front().GetEffectTargetTypes().size(), effect_count + 1);
  cards.pop_back();
}

}  // namespace

TEST(RewardCardPoolTest, ContainsOnlyTheTwoEligibleCardDefinitions) {
  ExpectRarePool(CardFactory::GetRewardPool());
}

TEST(RewardCardPoolTest, RareFilterReturnsTheEligibleCards) {
  ExpectRarePool(CardFactory::GetRewardPool(CardRarity::kRare));
}

TEST(RewardCardPoolTest, RaritiesWithoutEligibleCardsReturnEmptyCollections) {
  EXPECT_TRUE(CardFactory::GetRewardPool(CardRarity::kCommon).empty());
  EXPECT_TRUE(CardFactory::GetRewardPool(CardRarity::kVeryRare).empty());
  EXPECT_TRUE(CardFactory::GetRewardPool(CardRarity::kEpic).empty());
}

TEST(RewardCardPoolTest, ReturnedCardsKeepMetadataPriceAndEffects) {
  ExpectCompletePool(CardFactory::GetRewardPool());
  ExpectCompletePool(CardFactory::GetRewardPool(CardRarity::kRare));
}

TEST(RewardCardPoolTest, RepeatedCallsReturnIndependentCards) {
  auto first = CardFactory::GetRewardPool();
  const auto second = CardFactory::GetRewardPool();

  ModifyPool(first);

  ExpectCompletePool(second);
  ExpectCompletePool(CardFactory::GetRewardPool());
}

TEST(RewardCardPoolTest, EditingRewardCardsLeavesTheInitialDeckIntact) {
  const auto before = CardFactory::CreateInitialDeck();
  auto rewards = CardFactory::GetRewardPool();

  ModifyPool(rewards);

  const auto after = CardFactory::CreateInitialDeck();
  ASSERT_EQ(before.size(), 8u);
  ASSERT_EQ(after.size(), before.size());
  int strikes = 0;
  int defends = 0;
  for (const Card& card : after) {
    if (card.GetName() == "Strike") {
      ++strikes;
    } else if (card.GetName() == "Defend") {
      ++defends;
    }
    EXPECT_EQ(card.GetRarity(), CardRarity::kCommon);
    EXPECT_EQ(card.GetEffectTargetTypes().size(), 1u);
  }
  EXPECT_EQ(strikes, 4);
  EXPECT_EQ(defends, 4);
}

TEST(ShopCardPoolTest, ContainsOnlyTheTwoEligibleCardDefinitions) {
  ExpectRarePool(CardFactory::GetShopPool());
}

TEST(ShopCardPoolTest, RareFilterReturnsTheEligibleCards) {
  ExpectRarePool(CardFactory::GetShopPool(CardRarity::kRare));
}

TEST(ShopCardPoolTest, RaritiesWithoutEligibleCardsReturnEmptyCollections) {
  EXPECT_TRUE(CardFactory::GetShopPool(CardRarity::kCommon).empty());
  EXPECT_TRUE(CardFactory::GetShopPool(CardRarity::kVeryRare).empty());
  EXPECT_TRUE(CardFactory::GetShopPool(CardRarity::kEpic).empty());
}

TEST(ShopCardPoolTest, ReturnedCardsKeepMetadataPriceAndEffects) {
  ExpectCompletePool(CardFactory::GetShopPool());
  ExpectCompletePool(CardFactory::GetShopPool(CardRarity::kRare));
}

TEST(ShopCardPoolTest, EditingOneShopPoolLeavesLaterCallsIntact) {
  auto shop = CardFactory::GetShopPool();

  ModifyPool(shop);

  ExpectCompletePool(CardFactory::GetShopPool());
}

TEST(ShopCardPoolTest, ShopAndRewardCollectionsAreIndependent) {
  auto shop = CardFactory::GetShopPool();
  auto rewards = CardFactory::GetRewardPool();

  ModifyPool(shop);
  ExpectCompletePool(rewards);
  ExpectCompletePool(CardFactory::GetRewardPool());

  ModifyPool(rewards);
  ExpectCompletePool(CardFactory::GetShopPool());
}

TEST(CardPoolEligibilityTest, RewardAndShopFlagsAreIndependent) {
  using card_factory_internal::CardPool;
  using card_factory_internal::CardPoolEligibility;
  using card_factory_internal::IsEligibleForPool;
  const CardPoolEligibility reward_only{true, false};
  const CardPoolEligibility shop_only{false, true};
  const CardPoolEligibility both{true, true};
  const CardPoolEligibility neither{false, false};

  EXPECT_TRUE(IsEligibleForPool(reward_only, CardPool::kReward));
  EXPECT_FALSE(IsEligibleForPool(reward_only, CardPool::kShop));
  EXPECT_FALSE(IsEligibleForPool(shop_only, CardPool::kReward));
  EXPECT_TRUE(IsEligibleForPool(shop_only, CardPool::kShop));
  EXPECT_TRUE(IsEligibleForPool(both, CardPool::kReward));
  EXPECT_TRUE(IsEligibleForPool(both, CardPool::kShop));
  EXPECT_FALSE(IsEligibleForPool(neither, CardPool::kReward));
  EXPECT_FALSE(IsEligibleForPool(neither, CardPool::kShop));
}
