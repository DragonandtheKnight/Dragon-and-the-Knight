#pragma once

#include <functional>
#include <vector>

#include "ftxui/component/component_base.hpp"
#include "game/loot_offer.h"

class Card;

struct LootScreenActions {
  std::function<void(int choice_index)> on_take_card;
  std::function<void()> on_take_recovery;
  std::function<void()> on_skip;
  std::function<void()> on_open_backpack;
};

// card_choices and offer are read on every render, so they must outlive the
// screen.
ftxui::Component MakeLootScreen(int gold_reward,
                                const std::vector<Card>& card_choices,
                                const LootOffer& offer,
                                LootScreenActions actions,
                                int player_heal_percent = 100);
