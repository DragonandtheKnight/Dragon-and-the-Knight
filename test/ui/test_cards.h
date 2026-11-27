#pragma once

#include <vector>

#include "card/card.h"
#include "card/card_rarity.h"
#include "card/card_type.h"

// Plain cards with no effects, so screen tests can draw and click a full hand
// without depending on the game's card list.
inline std::vector<Card> TestDeck() {
  std::vector<Card> deck;
  for (int i = 0; i < 4; ++i) {
    deck.emplace_back("Strike", "Deal 6 damage.", CardRarity::kCommon,
                      CardType::kAttack, 1, 6);
  }
  for (int i = 0; i < 3; ++i) {
    deck.emplace_back("Guard", "Gain 5 block.", CardRarity::kCommon,
                      CardType::kDefense, 1, 5);
  }
  deck.emplace_back("First Aid", "Heal 4 HP.", CardRarity::kCommon,
                    CardType::kHeal, 1, 4);
  return deck;
}
