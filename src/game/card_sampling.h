#pragma once

#include <cstddef>
#include <vector>

#include "card/card.h"
#include "card/card_rarity.h"
#include "game/rng.h"

// Chance out of 100 that a draw picks each rarity.
int RarityWeight(CardRarity rarity);

// Draws up to count distinct cards from pool. Each draw picks a rarity by
// RarityWeight among the rarities still in the pool, then a card of it.
std::vector<Card> SampleCardsByRarity(std::vector<Card> pool, std::size_t count,
                                      Rng& rng);

// Five distinct reward cards, at least one of them very rare or epic.
std::vector<Card> SampleBossLoot(Rng& rng);
