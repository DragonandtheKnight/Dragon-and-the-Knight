#pragma once

#include <functional>

#include "ftxui/component/component_base.hpp"

class Combat;
class Player;

struct BattleScreenActions {
  // target_index is the enemy slot, or -1 for a card that needs no target.
  std::function<void(int hand_index, int target_index)> on_play_card;
  std::function<void()> on_end_turn;
  std::function<void()> on_open_deck;
};

// Reads player and combat on every redraw, so both must outlive the screen.
ftxui::Component MakeBattleScreen(const Player& player, const Combat& combat,
                                  int floor, BattleScreenActions actions);
