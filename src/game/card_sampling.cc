#include "game/card_sampling.h"

#include <cstddef>
#include <utility>
#include <vector>

#include "card/card_factory.h"

namespace {

constexpr std::size_t kBossLootCards = 5;

}  // namespace

int RarityWeight(CardRarity rarity) {
  switch (rarity) {
    case CardRarity::kCommon:
      return 50;
    case CardRarity::kRare:
      return 35;
    case CardRarity::kVeryRare:
      return 11;
    case CardRarity::kEpic:
      return 4;
  }
  return 0;
}

std::vector<Card> SampleCardsByRarity(std::vector<Card> pool, std::size_t count,
                                      Rng& rng) {
  std::vector<Card> picked;
  while (picked.size() < count && !pool.empty()) {
    // Weigh each card so the total weight of a rarity is RarityWeight.
    std::vector<int> weights;
    int total = 0;
    for (const Card& card : pool) {
      int same = 0;
      for (const Card& other : pool) {
        same += other.GetRarity() == card.GetRarity();
      }
      weights.push_back(RarityWeight(card.GetRarity()) * 1000 / same);
      total += weights.back();
    }
    int roll = rng.UniformInt(1, total);
    std::size_t index = 0;
    while (roll > weights[index]) {
      roll -= weights[index];
      ++index;
    }
    picked.push_back(std::move(pool[index]));
    pool.erase(pool.begin() + static_cast<std::ptrdiff_t>(index));
  }
  return picked;
}

std::vector<Card> SampleBossLoot(Rng& rng) {
  std::vector<Card> high = CardFactory::GetRewardPool(CardRarity::kVeryRare);
  for (Card& card : CardFactory::GetRewardPool(CardRarity::kEpic)) {
    high.push_back(std::move(card));
  }
  Card guaranteed = high[rng.PickIndex(static_cast<int>(high.size()))];

  std::vector<Card> rest;
  for (Card& card : CardFactory::GetRewardPool()) {
    if (card.GetName() != guaranteed.GetName()) {
      rest.push_back(std::move(card));
    }
  }
  std::vector<Card> loot =
      SampleCardsByRarity(std::move(rest), kBossLootCards - 1, rng);
  loot.push_back(std::move(guaranteed));
  rng.Shuffle(loot);
  return loot;
}
