#include "card/card_factory.h"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "card/block_effect.h"
#include "card/card.h"
#include "card/card_effect.h"
#include "card/card_pool_eligibility.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "card/damage_effect.h"
#include "card/effect_context.h"
#include "card/heal_effect.h"
#include "card/target_type.h"
#include "combat/combat.h"

namespace {

using card_factory_internal::CardPool;
using card_factory_internal::CardPoolEligibility;
using card_factory_internal::IsEligibleForPool;

std::string HealingText(int amount, int percent) {
  return std::to_string(ScaleByPercent(amount, percent)) + " HP";
}

struct CatalogEntry {
  Card (*create)();
  CardPoolEligibility eligibility;
};

class AddBuffEffect : public CardEffect {
 public:
  AddBuffEffect(Card tick, int rounds, TargetType target_type)
      : CardEffect(target_type, true),
        tick_(std::move(tick)),
        rounds_(rounds) {}

  void Apply(EffectContext& context) const override {
    if (context.combat != nullptr) {
      context.combat->GetBuff().AddBuff(tick_, rounds_);
    }
  }

  std::unique_ptr<CardEffect> Clone() const override {
    return std::make_unique<AddBuffEffect>(*this);
  }

 private:
  Card tick_;
  int rounds_;
};

// A tick runs after the round has handed its energy over, so on its own it only
// reaches the hand after the next one. AP cards therefore resolve their first
// round themselves and register one tick less.
class AddEnergyEffect : public CardEffect {
 public:
  explicit AddEnergyEffect(int amount)
      : CardEffect(TargetType::kSelf, false), amount_(amount) {}

  void Apply(EffectContext& context) const override {
    if (context.combat != nullptr) {
      context.combat->AddNextAp(amount_);
    }
  }

  std::unique_ptr<CardEffect> Clone() const override {
    return std::make_unique<AddEnergyEffect>(*this);
  }

 private:
  int amount_;
};

Card MakeBuffCard(Card card, int rounds, std::unique_ptr<CardEffect> tick) {
  const TargetType target_type = tick->GetTargetType();
  Card tick_card = card;
  tick_card.AddEffect(std::move(tick));
  card.AddEffect(std::make_unique<AddBuffEffect>(std::move(tick_card), rounds,
                                                 target_type));
  return card;
}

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
    {CardFactory::CreateHealingSpell, kRewardAndShop},
    {CardFactory::CreateHealingPotion, kRewardAndShop},
    {CardFactory::CreateDefensePotion, kRewardAndShop},
    {CardFactory::CreateDefenseSpell, kRewardAndShop},
    {CardFactory::CreateContinuedDamage, kRewardAndShop},
    {CardFactory::CreateEnergyPotion, kRewardAndShop},
    {CardFactory::CreateHalo, kRewardAndShop},
    {CardFactory::CreateGoldenApple, kRewardAndShop},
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
  constexpr int kDamage = 8;
  Card card("Strike", "Deal 8 damage to one enemy.", CardRarity::kCommon,
            CardType::kAttack, 1, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kSingleEnemy));
  return card;
}

Card CardFactory::CreateDefend() {
  constexpr int kShield = 10;
  Card card("Defend", "Gain 10 shield.", CardRarity::kCommon,
            CardType::kDefense, 1, kShield);
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateLifeDrain() {
  static constexpr int kDamage = 10;
  static constexpr int kHealing = 10;
  Card card("Life Drain", [](int percent) {
    return "Deal " + std::to_string(kDamage) + " damage.\nHeal " +
           HealingText(kHealing, percent) + ".";
  }, CardRarity::kRare, CardType::kAttack, 2, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kSingleEnemy));
  card.AddEffect(std::make_unique<HealEffect>(kHealing, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateWhirlwind() {
  constexpr int kDamage = 5;
  Card card("Whirlwind", "Deal 5 damage to all enemies.", CardRarity::kRare,
            CardType::kAttack, 1, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kAllEnemies));
  return card;
}

Card CardFactory::CreateHeavyStrike() {
  constexpr int kDamage = 18;
  Card card("Heavy Strike", "Deal 18 damage to one enemy.", CardRarity::kCommon,
            CardType::kAttack, 2, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kSingleEnemy));
  return card;
}

Card CardFactory::CreateRecovery() {
  static constexpr int kHealing = 8;
  Card card("Recovery", [](int percent) {
    return "Heal " + HealingText(kHealing, percent) + ".";
  }, CardRarity::kCommon, CardType::kHeal, 1, kHealing);
  card.AddEffect(std::make_unique<HealEffect>(kHealing, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateGuard() {
  constexpr int kShield = 28;
  Card card("Guard", "Gain 28 shield.", CardRarity::kCommon, CardType::kDefense,
            2, kShield);
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateShieldBash() {
  constexpr int kDamage = 10;
  constexpr int kShield = 12;
  Card card("Shield Bash", "Deal 10 damage to one enemy, then gain 12 shield.",
            CardRarity::kCommon, CardType::kAttack, 2, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kSingleEnemy));
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateCleave() {
  constexpr int kDamage = 10;
  Card card("Cleave", "Deal 10 damage to all enemies.", CardRarity::kRare,
            CardType::kAttack, 2, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kAllEnemies));
  return card;
}

Card CardFactory::CreateFirstAid() {
  static constexpr int kHealing = 15;
  static constexpr int kShield = 5;
  Card card("First Aid", [](int percent) {
    return "Heal " + HealingText(kHealing, percent) + ".\nGain " +
           std::to_string(kShield) + " shield.";
  }, CardRarity::kRare, CardType::kHeal, 2, kHealing);
  card.AddEffect(std::make_unique<HealEffect>(kHealing, TargetType::kSelf));
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateHealingSpell() {
  static constexpr int kHealing = 10;
  static constexpr int kRounds = 3;
  Card card("Healing Spell", [](int percent) {
    return "Heal " + HealingText(kHealing, percent) + " each round for " +
           std::to_string(kRounds) + " rounds.";
  }, CardRarity::kVeryRare, CardType::kHeal, 2, kHealing);
  return MakeBuffCard(std::move(card), kRounds,
                      std::make_unique<HealEffect>(kHealing));
}

Card CardFactory::CreateHealingPotion() {
  static constexpr int kHealing = 3;
  static constexpr int kRounds = 5;
  Card card("Healing Potion", [](int percent) {
    return "Heal " + HealingText(kHealing, percent) + " each round for " +
           std::to_string(kRounds) + " rounds.";
  }, CardRarity::kCommon, CardType::kHeal, 1, kHealing);
  return MakeBuffCard(std::move(card), kRounds,
                      std::make_unique<HealEffect>(kHealing));
}

Card CardFactory::CreateDefensePotion() {
  constexpr int kShield = 4;
  constexpr int kRounds = 5;
  Card card("Defense Potion", "Gain 4 shield each round for 5 rounds.",
            CardRarity::kRare, CardType::kDefense, 1, kShield);
  return MakeBuffCard(std::move(card), kRounds,
                      std::make_unique<BlockEffect>(kShield));
}

Card CardFactory::CreateDefenseSpell() {
  constexpr int kShield = 12;
  constexpr int kRounds = 3;
  Card card("Defense Spell", "Gain 12 shield each round for 3 rounds.",
            CardRarity::kVeryRare, CardType::kDefense, 2, kShield);
  return MakeBuffCard(std::move(card), kRounds,
                      std::make_unique<BlockEffect>(kShield));
}

Card CardFactory::CreateContinuedDamage() {
  constexpr int kDamage = 3;
  constexpr int kRounds = 4;
  Card card("Continued Damage",
            "Deal 3 damage to all enemies each round for 4 rounds.",
            CardRarity::kCommon, CardType::kAttack, 1, kDamage);
  return MakeBuffCard(
      std::move(card), kRounds,
      std::make_unique<DamageEffect>(kDamage, TargetType::kAllEnemies));
}

Card CardFactory::CreateEnergyPotion() {
  constexpr int kEnergy = 1;
  constexpr int kRounds = 4;
  Card card("Energy Potion", "Gain 1 AP each round for 4 rounds.",
            CardRarity::kRare, CardType::kSpecial, 2, kEnergy);
  Card tick_card = card;
  tick_card.AddEffect(std::make_unique<AddEnergyEffect>(kEnergy));
  card.AddEffect(std::make_unique<AddEnergyEffect>(kEnergy));
  card.AddEffect(std::make_unique<AddBuffEffect>(
      std::move(tick_card), kRounds - 1, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateHalo() {
  static constexpr int kEnergy = 1;
  static constexpr int kShield = 5;
  static constexpr int kHealing = 5;
  static constexpr int kRounds = 5;
  Card card("Halo", [](int percent) {
    return "Gain " + std::to_string(kEnergy) + " AP, " +
           HealingText(kHealing, percent) + " and " + std::to_string(kShield) +
           " shield each round for " + std::to_string(kRounds) + " rounds.";
  }, CardRarity::kEpic, CardType::kSpecial, 3, kShield);
  Card tick_card = card;
  tick_card.AddEffect(std::make_unique<AddEnergyEffect>(kEnergy));
  tick_card.AddEffect(
      std::make_unique<HealEffect>(kHealing, TargetType::kSelf));
  tick_card.AddEffect(
      std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  card.AddEffect(std::make_unique<AddEnergyEffect>(kEnergy));
  card.AddEffect(std::make_unique<HealEffect>(kHealing, TargetType::kSelf));
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  card.AddEffect(std::make_unique<AddBuffEffect>(
      std::move(tick_card), kRounds - 1, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateGoldenApple() {
  static constexpr int kShield = 10;
  static constexpr int kHealing = 10;
  static constexpr int kHealingPerRound = 5;
  static constexpr int kRounds = 3;
  Card card("Golden Apple", [](int percent) {
    return "Gain " + std::to_string(kShield) + " shield and heal " +
           HealingText(kHealing, percent) + ", then heal " +
           HealingText(kHealingPerRound, percent) + " each round for " +
           std::to_string(kRounds) + " rounds.";
  }, CardRarity::kVeryRare, CardType::kHeal, 2, kHealing);
  Card tick_card = card;
  tick_card.AddEffect(
      std::make_unique<HealEffect>(kHealingPerRound, TargetType::kSelf));
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  card.AddEffect(std::make_unique<HealEffect>(kHealing, TargetType::kSelf));
  card.AddEffect(std::make_unique<AddBuffEffect>(
      std::move(tick_card), kRounds, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateFortress() {
  constexpr int kShield = 50;
  Card card("Fortress", "Gain 50 shield.", CardRarity::kEpic,
            CardType::kDefense, 3, kShield);
  card.AddEffect(std::make_unique<BlockEffect>(kShield, TargetType::kSelf));
  return card;
}

Card CardFactory::CreateExecution() {
  constexpr int kDamage = 34;
  Card card("Execution", "Deal 34 damage to one enemy.", CardRarity::kEpic,
            CardType::kAttack, 3, kDamage);
  card.AddEffect(
      std::make_unique<DamageEffect>(kDamage, TargetType::kSingleEnemy));
  return card;
}

Card CardFactory::CreateDragonsFury() {
  constexpr int kDamage = 26;
  constexpr int kShield = 20;
  Card card("Dragon's Fury",
            "Deal 26 damage to all enemies, then gain 20 shield.",
            CardRarity::kEpic, CardType::kAttack, 5, kDamage);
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
