#include <algorithm>
#include <memory>
#include <optional>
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

struct PoolCard {
  const char* name;
  CardRarity rarity;
  int cost;
  int price;
  int damage;
  int healing;
  int shield;
  std::vector<TargetType> targets;
};

const PoolCard kExpectedCards[] = {
    {"Heavy Strike",
     CardRarity::kCommon,
     2,
     20,
     18,
     0,
     0,
     {TargetType::kSingleEnemy}},
    {"Recovery", CardRarity::kCommon, 1, 20, 0, 8, 0, {TargetType::kSelf}},
    {"Guard", CardRarity::kCommon, 2, 20, 0, 0, 28, {TargetType::kSelf}},
    {"Shield Bash",
     CardRarity::kCommon,
     2,
     20,
     10,
     0,
     12,
     {TargetType::kSingleEnemy, TargetType::kSelf}},
    {"Life Drain",
     CardRarity::kRare,
     2,
     50,
     10,
     10,
     0,
     {TargetType::kSingleEnemy, TargetType::kSelf}},
    {"Whirlwind", CardRarity::kRare, 1, 50, 5, 0, 0, {TargetType::kAllEnemies}},
    {"Cleave", CardRarity::kRare, 2, 50, 10, 0, 0, {TargetType::kAllEnemies}},
    {"First Aid",
     CardRarity::kRare,
     2,
     50,
     0,
     15,
     5,
     {TargetType::kSelf, TargetType::kSelf}},
    {"Healing Spell",
     CardRarity::kVeryRare,
     2,
     80,
     0,
     0,
     0,
     {TargetType::kSelf}},
    {"Healing Potion",
     CardRarity::kCommon,
     1,
     20,
     0,
     0,
     0,
     {TargetType::kSelf}},
    {"Defense Potion", CardRarity::kRare, 1, 50, 0, 0, 0, {TargetType::kSelf}},
    {"Defense Spell",
     CardRarity::kVeryRare,
     2,
     80,
     0,
     0,
     0,
     {TargetType::kSelf}},
    {"Continued Damage",
     CardRarity::kCommon,
     1,
     20,
     0,
     0,
     0,
     {TargetType::kAllEnemies}},
    {"Energy Potion",
     CardRarity::kRare,
     2,
     50,
     0,
     0,
     0,
     {TargetType::kSelf, TargetType::kSelf}},
    {"Halo",
     CardRarity::kEpic,
     3,
     120,
     0,
     5,
     5,
     {TargetType::kSelf, TargetType::kSelf, TargetType::kSelf,
      TargetType::kSelf}},
    {"Golden Apple",
     CardRarity::kVeryRare,
     2,
     80,
     0,
     10,
     10,
     {TargetType::kSelf, TargetType::kSelf, TargetType::kSelf}},
    {"Fortress", CardRarity::kEpic, 3, 120, 0, 0, 50, {TargetType::kSelf}},
    {"Execution",
     CardRarity::kEpic,
     3,
     120,
     34,
     0,
     0,
     {TargetType::kSingleEnemy}},
    {"Dragon's Fury",
     CardRarity::kEpic,
     5,
     120,
     26,
     0,
     20,
     {TargetType::kAllEnemies, TargetType::kSelf}},
};

const PoolCard* FindExpectedCard(const std::string& name) {
  for (const PoolCard& expected : kExpectedCards) {
    if (name == expected.name) {
      return &expected;
    }
  }
  return nullptr;
}

void ExpectPool(const std::vector<Card>& cards,
                std::optional<CardRarity> rarity = std::nullopt) {
  std::vector<std::string> actual_names;
  for (const Card& card : cards) {
    actual_names.push_back(card.GetName());
    const PoolCard* expected = FindExpectedCard(card.GetName());
    ASSERT_NE(expected, nullptr) << card.GetName();
    EXPECT_EQ(card.GetRarity(), expected->rarity);
    if (rarity) {
      EXPECT_EQ(card.GetRarity(), *rarity);
    }
  }

  std::vector<std::string> expected_names;
  for (const PoolCard& expected : kExpectedCards) {
    if (!rarity || expected.rarity == *rarity) {
      expected_names.push_back(expected.name);
    }
  }
  std::sort(actual_names.begin(), actual_names.end());
  std::sort(expected_names.begin(), expected_names.end());
  EXPECT_EQ(actual_names, expected_names);
}

void ExpectExistingDefinitionMetadata(const Card& card,
                                      const Card& definition) {
  EXPECT_EQ(card.GetDescription(), definition.GetDescription());
  EXPECT_EQ(card.GetType(), definition.GetType());
  EXPECT_EQ(card.GetValue(), definition.GetValue());
}

void ExpectCatalogCard(const Card& card) {
  SCOPED_TRACE(card.GetName());
  const PoolCard* expected = FindExpectedCard(card.GetName());
  ASSERT_NE(expected, nullptr);
  EXPECT_FALSE(card.GetDescription().empty());
  EXPECT_EQ(card.GetRarity(), expected->rarity);
  EXPECT_EQ(card.GetCost(), expected->cost);
  EXPECT_EQ(card.GetPrice(), expected->price);
  ASSERT_EQ(card.GetEffectTargetTypes(), expected->targets);
  if (card.GetName() == "Life Drain") {
    ExpectExistingDefinitionMetadata(card, CardFactory::CreateLifeDrain());
  } else if (card.GetName() == "Whirlwind") {
    ExpectExistingDefinitionMetadata(card, CardFactory::CreateWhirlwind());
  }

  Player player("Knight", 30, 42);
  player.TakeDamage(10);
  Goblin target(3, 43), other(3, 44);
  std::vector<EffectContext> contexts;
  for (TargetType type : expected->targets) {
    EffectContext context;
    context.caster_player = &player;
    if (type == TargetType::kSingleEnemy) {
      context.target_enemy = &target;
    } else if (type == TargetType::kAllEnemies) {
      context.enemy_targets = {&target, &other};
    }
    contexts.push_back(context);
  }

  card.ApplyEffect(contexts);

  EXPECT_EQ(target.GetHp(), 50 - expected->damage);
  const int other_damage = expected->targets.front() == TargetType::kAllEnemies
                               ? expected->damage
                               : 0;
  EXPECT_EQ(other.GetHp(), 50 - other_damage);
  EXPECT_EQ(player.GetHp(), std::min(30, 20 + expected->healing));
  EXPECT_EQ(player.GetShield(), expected->shield);
}

void ExpectCompletePool(const std::vector<Card>& cards,
                        std::optional<CardRarity> rarity = std::nullopt) {
  ExpectPool(cards, rarity);
  for (const Card& card : cards) {
    ExpectCatalogCard(card);
  }
}

void ModifyPool(std::vector<Card>& cards) {
  ASSERT_GE(cards.size(), 2u);
  const auto effect_count = cards.front().GetEffectTargetTypes().size();
  cards.front().AddEffect(std::make_unique<BlockEffect>(1, TargetType::kSelf));
  EXPECT_EQ(cards.front().GetEffectTargetTypes().size(), effect_count + 1);
  cards.pop_back();
}

}  // namespace

TEST(RewardCardPoolTest, ContainsOnlyEligibleCardDefinitions) {
  ExpectPool(CardFactory::GetRewardPool());
}

TEST(RewardCardPoolTest, RareFilterReturnsOnlyEligibleRareCards) {
  ExpectPool(CardFactory::GetRewardPool(CardRarity::kRare), CardRarity::kRare);
}

TEST(RewardCardPoolTest, OtherRarityFiltersReturnExactlyTheirEligibleCards) {
  for (CardRarity rarity :
       {CardRarity::kCommon, CardRarity::kVeryRare, CardRarity::kEpic}) {
    ExpectPool(CardFactory::GetRewardPool(rarity), rarity);
  }
}

TEST(RewardCardPoolTest, ReturnedCardsKeepMetadataPriceAndEffects) {
  ExpectCompletePool(CardFactory::GetRewardPool());
  ExpectCompletePool(CardFactory::GetRewardPool(CardRarity::kRare),
                     CardRarity::kRare);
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

TEST(ShopCardPoolTest, ContainsOnlyEligibleCardDefinitions) {
  ExpectPool(CardFactory::GetShopPool());
}

TEST(ShopCardPoolTest, RareFilterReturnsOnlyEligibleRareCards) {
  ExpectPool(CardFactory::GetShopPool(CardRarity::kRare), CardRarity::kRare);
}

TEST(ShopCardPoolTest, OtherRarityFiltersReturnExactlyTheirEligibleCards) {
  for (CardRarity rarity :
       {CardRarity::kCommon, CardRarity::kVeryRare, CardRarity::kEpic}) {
    ExpectPool(CardFactory::GetShopPool(rarity), rarity);
  }
}

TEST(ShopCardPoolTest, ReturnedCardsKeepMetadataPriceAndEffects) {
  ExpectCompletePool(CardFactory::GetShopPool());
  ExpectCompletePool(CardFactory::GetShopPool(CardRarity::kRare),
                     CardRarity::kRare);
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
