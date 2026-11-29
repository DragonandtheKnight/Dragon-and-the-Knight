#include "card/card_factory.h"

#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "card/block_effect.h"
#include "card/card.h"
#include "card/card_pool_eligibility.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "card/damage_effect.h"
#include "card/heal_effect.h"
#include "card/target_type.h"

namespace {

using card_factory_internal::CardPool;
using card_factory_internal::CardPoolEligibility;
using card_factory_internal::IsEligibleForPool;

struct CatalogEntry {
  Card (*create)();
  CardPoolEligibility eligibility;
};

// Eligibility flags are reward, then shop.
constexpr CatalogEntry kCatalog[] = {
    {CardFactory::CreateStrike, {false, false}},
    {CardFactory::CreateDefend, {false, false}},
    {CardFactory::CreateLifeDrain, {true, true}},
    {CardFactory::CreateWhirlwind, {true, true}},
};

std::vector<Card> CreatePool(CardPool pool,
                             std::optional<CardRarity> rarity = std::nullopt) {
  std::vector<Card> cards;
  for (const CatalogEntry& entry : kCatalog) {
    if (!IsEligibleForPool(entry.eligibility, pool)) {
      continue;
    }
    Card card = entry.create();
    if (!rarity || card.GetRarity() == *rarity) {
      cards.push_back(std::move(card));
    }
  }
  return cards;
}

}  // namespace

Card CardFactory::CreateStrike() {
  constexpr int kDamage = 5;
  Card card("Strike", "Deal 5 damage to one enemy.", CardRarity::kCommon,
            CardType::kAttack, 1, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kSingleEnemy));
  return card;
}

Card CardFactory::CreateDefend() {
  constexpr int kShield = 5;
  Card card("Defend", "Gain 5 shield.", CardRarity::kCommon, CardType::kDefense,
            1, kShield);
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateLifeDrain() {
  constexpr int kDamage = 5;
  Card card("Life Drain", "Deal 5 damage to one enemy, then heal 2 HP.",
            CardRarity::kRare, CardType::kAttack, 2, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kSingleEnemy));
  card.AddEffect(std::make_unique<HealEffect>(2, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateWhirlwind() {
  constexpr int kDamage = 3;
  Card card("Whirlwind", "Deal 3 damage to all enemies.", CardRarity::kRare,
            CardType::kAttack, 1, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kAllEnemies));
  return card;
}

std::vector<Card> CardFactory::CreateInitialDeck() {
  constexpr int kCopiesPerCard = 4;
  std::vector<Card> cards;
  cards.reserve(2 * kCopiesPerCard);
  for (int i = 0; i < kCopiesPerCard; ++i) {
    cards.push_back(CreateStrike());
  }
  for (int i = 0; i < kCopiesPerCard; ++i) {
    cards.push_back(CreateDefend());
  }
  return cards;
}

std::vector<Card> CardFactory::GetRewardPool() {
  return CreatePool(CardPool::kReward);
}

std::vector<Card> CardFactory::GetRewardPool(CardRarity rarity) {
  return CreatePool(CardPool::kReward, rarity);
}

std::vector<Card> CardFactory::GetShopPool() {
  return CreatePool(CardPool::kShop);
}

std::vector<Card> CardFactory::GetShopPool(CardRarity rarity) {
  return CreatePool(CardPool::kShop, rarity);
}
