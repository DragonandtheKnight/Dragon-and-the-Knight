#pragma once

// What a won battle still lets the knight take besides gold.
struct LootOffer {
  // Loot cards that can still be taken.
  int picks_left = 0;
  // The recovery choice, open until a card or it is taken.
  bool recovery = false;
  // Raises max HP when true, heals when false.
  bool recovery_raises_max_hp = false;
  int recovery_amount = 0;
};
