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
  static Card CreateHeavyStrike();
  static Card CreateRecovery();
  static Card CreateGuard();
  static Card CreateShieldBash();
  static Card CreateCleave();
  static Card CreateFirstAid();
  static Card CreateHealingSpell();
  static Card CreateHealingPotion();
  static Card CreateDefensePotion();
  static Card CreateDefenseSpell();
  static Card CreateContinuedDamage();
  static Card CreateEnergyPotion();
  static Card CreateHalo();
  static Card CreateGoldenApple();
  static Card CreateFortress();
  static Card CreateExecution();
  static Card CreateDragonsFury();

  static std::vector<Card> CreateInitialDeck();
  static std::vector<Card> GetRewardPool();
  static std::vector<Card> GetRewardPool(CardRarity rarity);
  static std::vector<Card> GetShopPool();
  static std::vector<Card> GetShopPool(CardRarity rarity);
};
