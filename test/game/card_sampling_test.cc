#include "game/card_sampling.h"

#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "card/card.h"
#include "card/card_factory.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "game/rng.h"
#include "gtest/gtest.h"

namespace {

Card Make(const std::string& name, CardRarity rarity) {
  return Card(name, "A card.", rarity, CardType::kAttack, 1, 1);
}

bool IsHigh(const Card& card) {
  return card.GetRarity() == CardRarity::kVeryRare ||
         card.GetRarity() == CardRarity::kEpic;
}

}  // namespace

TEST(CardSamplingTest, WeightsAddUpToOneHundred) {
  int total = 0;
  for (CardRarity rarity : {CardRarity::kCommon, CardRarity::kRare,
                            CardRarity::kVeryRare, CardRarity::kEpic}) {
    total += RarityWeight(rarity);
  }
  EXPECT_EQ(total, 100);
}

TEST(CardSamplingTest, DrawsDistinctCardsFromThePool) {
  Rng rng(7);
  const std::vector<Card> pool = CardFactory::GetRewardPool();
  std::set<std::string> names;
  for (const Card& card : pool) {
    names.insert(card.GetName());
  }

  const std::vector<Card> cards = SampleCardsByRarity(pool, 4, rng);

  ASSERT_EQ(cards.size(), 4u);
  std::set<std::string> drawn;
  for (const Card& card : cards) {
    EXPECT_TRUE(names.count(card.GetName())) << card.GetName();
    EXPECT_TRUE(drawn.insert(card.GetName()).second) << card.GetName();
  }
}

TEST(CardSamplingTest, StopsWhenThePoolRunsOut) {
  Rng rng(7);
  const std::vector<Card> cards = SampleCardsByRarity(
      {Make("A", CardRarity::kCommon), Make("B", CardRarity::kEpic)}, 5, rng);

  EXPECT_EQ(cards.size(), 2u);
}

TEST(CardSamplingTest, UsesOnlyTheRaritiesInThePool) {
  Rng rng(7);
  const std::vector<Card> cards = SampleCardsByRarity(
      {Make("A", CardRarity::kEpic), Make("B", CardRarity::kEpic)}, 1, rng);

  ASSERT_EQ(cards.size(), 1u);
  EXPECT_EQ(cards[0].GetRarity(), CardRarity::kEpic);
}

TEST(CardSamplingTest, RarityFrequenciesFollowTheWeights) {
  constexpr int kDraws = 20000;
  Rng rng(2024);
  const std::vector<Card> pool = CardFactory::GetRewardPool();
  std::map<CardRarity, int> counts;
  for (int i = 0; i < kDraws; ++i) {
    ++counts[SampleCardsByRarity(pool, 1, rng)[0].GetRarity()];
  }

  for (CardRarity rarity : {CardRarity::kCommon, CardRarity::kRare,
                            CardRarity::kVeryRare, CardRarity::kEpic}) {
    const double share = 100.0 * counts[rarity] / kDraws;
    EXPECT_NEAR(share, RarityWeight(rarity), 1.5);
  }
}

TEST(CardSamplingTest, BossLootHasFiveDistinctCardsAndAHighOne) {
  for (std::uint32_t seed = 0; seed < 200; ++seed) {
    SCOPED_TRACE(seed);
    Rng rng(seed);
    const std::vector<Card> loot = SampleBossLoot(rng);

    ASSERT_EQ(loot.size(), 5u);
    std::set<std::string> names;
    bool has_high = false;
    for (const Card& card : loot) {
      EXPECT_TRUE(names.insert(card.GetName()).second) << card.GetName();
      EXPECT_NE(card.GetName(), "Strike");
      EXPECT_NE(card.GetName(), "Defend");
      has_high |= IsHigh(card);
    }
    EXPECT_TRUE(has_high);
  }
}
