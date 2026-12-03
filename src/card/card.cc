#include "card/card.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "card/card_effect.h"
#include "card/card_rarity.h"
#include "card/effect_context.h"

namespace {

int DefaultCardPrice(CardRarity rarity) {
  switch (rarity) {
    case CardRarity::kRare:
      return 50;
    case CardRarity::kVeryRare:
      return 80;
    case CardRarity::kEpic:
      return 120;
    case CardRarity::kCommon:
      return 20;
  }
  return 20;
}

void ApplyEffectWithCallbacks(const CardEffect& effect,
                              EffectContext& context) {
  if (context.before_effect) {
    context.before_effect(context);
  }
  effect.Apply(context);
  if (context.after_effect) {
    context.after_effect(context);
  }
}

}  // namespace

Card::Card(std::string name, std::string description, CardRarity rarity,
           CardType type, int cost, int value)
    : Card(std::move(name), std::move(description), rarity, type, cost, value,
           DefaultCardPrice(rarity)) {}

Card::Card(std::string name, HealingDescription description, CardRarity rarity,
           CardType type, int cost, int value)
    : Card(std::move(name), description(100), rarity, type, cost, value) {
  healing_description_ = std::move(description);
}

Card::Card(std::string name, std::string description, CardRarity rarity,
           CardType type, int cost, int value, int price)
    : name_(std::move(name)),
      description_(std::move(description)),
      rarity_(rarity),
      type_(type),
      cost_(cost),
      value_(value),
      price_(price) {}

Card::Card(const Card& other)
    : Card(other.name_, other.description_, other.rarity_, other.type_,
           other.cost_, other.value_, other.price_) {
  healing_description_ = other.healing_description_;
  effects_.reserve(other.effects_.size());
  for (const auto& effect : other.effects_) {
    AddEffect(effect->Clone());
  }
}

Card& Card::operator=(const Card& other) {
  if (this != &other) {
    // Finish cloning before replacing this card, so a failed clone leaves it
    // unchanged. Move assignment then transfers the completed copy.
    Card copy(other);
    *this = std::move(copy);
  }
  return *this;
}

std::string Card::GetName() const { return name_; }

std::string Card::GetDescription(int player_heal_percent) const {
  return healing_description_ && player_heal_percent != 100
             ? healing_description_(player_heal_percent)
             : description_;
}

CardRarity Card::GetRarity() const { return rarity_; }

int Card::GetCost() const { return cost_; }

int Card::GetPrice() const { return price_; }

CardType Card::GetType() const { return type_; }

int Card::GetValue() const { return value_; }

void Card::AddEffect(std::unique_ptr<CardEffect> effect) {
  if (!effect) {
    throw std::invalid_argument("Card::AddEffect: effect must not be null");
  }
  effects_.push_back(std::move(effect));
}

std::vector<TargetType> Card::GetEffectTargetTypes() const {
  std::vector<TargetType> target_types;
  target_types.reserve(effects_.size());
  for (const auto& effect : effects_) {
    target_types.push_back(effect->GetTargetType());
  }
  return target_types;
}

bool Card::EffectUsesExplicitTargeting(std::size_t index) const {
  return effects_.at(index)->UsesExplicitTargeting();
}

void Card::ApplyEffect(EffectContext& context) const {
  for (const auto& effect : effects_) {
    ApplyEffectWithCallbacks(*effect, context);
  }
}

void Card::ApplyEffect(std::vector<EffectContext>& contexts) const {
  if (contexts.size() != effects_.size()) {
    throw std::invalid_argument(
        "Card::ApplyEffect: expected one context per effect");
  }

  for (std::size_t i = 0; i < effects_.size(); ++i) {
    ApplyEffectWithCallbacks(*effects_[i], contexts[i]);
  }
}

void Card::ApplyEffect(Player& player, Enemy& enemy) const {
  EffectContext context;
  context.player = &player;
  context.target = &enemy;
  ApplyEffect(context);
}
