#pragma once

#include <functional>
#include <string>
#include <vector>

#include "ftxui/component/component_base.hpp"

enum class GameOutcome {
  kVictory,
  kDefeat,
};

ftxui::Component MakeGameOverScreen(
    GameOutcome outcome, int total_gold_gained, int floor,
    std::function<void()> on_back_to_main_menu,
    const std::vector<std::string>& enemy_names = {});
