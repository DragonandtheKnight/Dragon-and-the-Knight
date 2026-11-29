#pragma once

#include <functional>

#include "ftxui/component/component_base.hpp"
#include "game/difficulty.h"

struct NewGameScreenActions {
  std::function<void()> on_start;
  std::function<void()> on_back;
};

ftxui::Component MakeNewGameScreen(Difficulty difficulty,
                                   NewGameScreenActions actions);
