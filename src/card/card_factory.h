#pragma once

#include <vector>

#include "card/card.h"
#include "card/card_rarity.h"

class CardFactory {
 public:
  static Card CreateStrike();
  static Card CreateDefend();
  static Card CreateLifeDrain();
  static Card CreateWhirlwind();

  static std::vector<Card> CreateInitialDeck();
  static std::vector<Card> GetRewardPool();
  static std::vector<Card> GetRewardPool(CardRarity rarity);
  static std::vector<Card> GetShopPool();
  static std::vector<Card> GetShopPool(CardRarity rarity);
};
