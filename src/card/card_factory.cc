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

constexpr CardPoolEligibility kStarterOnly{false, false};
constexpr CardPoolEligibility kRewardAndShop{true, true};

constexpr CatalogEntry kCatalog[] = {
    {CardFactory::CreateStrike, kStarterOnly},
    {CardFactory::CreateDefend, kStarterOnly},
    {CardFactory::CreateLifeDrain, kRewardAndShop},
    {CardFactory::CreateWhirlwind, kRewardAndShop},
    {CardFactory::CreateHeavyStrike, kRewardAndShop},
    {CardFactory::CreateRecovery, kRewardAndShop},
    {CardFactory::CreateGuard, kRewardAndShop},
    {CardFactory::CreateShieldBash, kRewardAndShop},
    {CardFactory::CreateCleave, kRewardAndShop},
    {CardFactory::CreateFirstAid, kRewardAndShop},
    {CardFactory::CreateFortress, kRewardAndShop},
    {CardFactory::CreateExecution, kRewardAndShop},
    {CardFactory::CreateDragonsFury, kRewardAndShop},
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

Card CardFactory::CreateHeavyStrike() {
  constexpr int kDamage = 12;
  Card card("Heavy Strike", "Deal 12 damage to one enemy.", CardRarity::kCommon,
            CardType::kAttack, 2, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kSingleEnemy));
  return card;
}

Card CardFactory::CreateRecovery() {
  constexpr int kHealing = 5;
  Card card("Recovery", "Heal yourself for 5 HP.", CardRarity::kCommon,
            CardType::kHeal, 1, kHealing);
  card.AddEffect(std::make_unique<HealEffect>(kHealing, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateGuard() {
  constexpr int kShield = 12;
  Card card("Guard", "Gain 12 shield.", CardRarity::kCommon, CardType::kDefense,
            2, kShield);
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateShieldBash() {
  constexpr int kDamage = 5;
  constexpr int kShield = 5;
  Card card("Shield Bash", "Deal 5 damage to one enemy, then gain 5 shield.",
            CardRarity::kCommon, CardType::kAttack, 2, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kSingleEnemy));
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateCleave() {
  constexpr int kDamage = 8;
  Card card("Cleave", "Deal 8 damage to all enemies.", CardRarity::kRare,
            CardType::kAttack, 2, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kAllEnemies));
  return card;
}

Card CardFactory::CreateFirstAid() {
  constexpr int kHealing = 8;
  constexpr int kShield = 5;
  Card card("First Aid", "Heal yourself for 8 HP, then gain 5 shield.",
            CardRarity::kRare, CardType::kHeal, 2, kHealing);
  card.AddEffect(std::make_unique<HealEffect>(kHealing, TargetType::kSelf));
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateFortress() {
  constexpr int kShield = 22;
  Card card("Fortress", "Gain 22 shield.", CardRarity::kVeryRare,
            CardType::kDefense, 3, kShield);
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateExecution() {
  constexpr int kDamage = 25;
  Card card("Execution", "Deal 25 damage to one enemy.", CardRarity::kVeryRare,
            CardType::kAttack, 3, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kSingleEnemy));
  return card;
}

Card CardFactory::CreateDragonsFury() {
  constexpr int kDamage = 15;
  constexpr int kShield = 10;
  Card card("Dragon's Fury",
            "Deal 15 damage to all enemies, then gain 10 shield.",
            CardRarity::kEpic, CardType::kAttack, 3, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kAllEnemies));
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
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
