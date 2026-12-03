#pragma once

#include <vector>

#include "card/card.h"
#include "level/level.h"

class Shop : public Level {
 public:
  Shop(int id, std::vector<Card> cards, std::vector<int> prices);

  void Enter(Player& player) override;
  void DisplayCards() const;
  bool Buy(Player& player, int index);
  bool Sell(Player& player, int index);
  const std::vector<Card>& GetCards() const;
  const std::vector<int>& GetPrices() const;
  // Offer indices remain stable after a purchase.
  bool IsOfferAvailable(int index) const;

  // confirmation path for a full eight card deck.
  bool ConfirmExchange(Player& player, int shop_index, int deck_index);

 private:
  std::vector<Card> card_list_;
  std::vector<int> prices_;
  std::vector<bool> sold_;
};
