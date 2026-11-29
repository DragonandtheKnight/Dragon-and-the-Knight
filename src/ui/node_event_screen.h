#pragma once

#include <functional>

#include "ftxui/component/component_base.hpp"

class Level;
class Player;

struct NodeEventScreenActions {
  // An event's choice, by index.
  std::function<void(int choice_index)> on_choose;
  std::function<void()> on_leave;
};

// Shows an event, rest or entertainment level after the player enters it.
// Reads player and level on every redraw, so both must outlive the screen.
ftxui::Component MakeNodeEventScreen(const Player& player, const Level& level,
                                     int floor, NodeEventScreenActions actions);
