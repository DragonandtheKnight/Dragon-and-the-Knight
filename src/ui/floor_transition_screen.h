#pragma once

#include <functional>

#include "ftxui/component/component_base.hpp"

// Shown after the boss of cleared_floor is beaten. On the final floor,
// continuing ends the run. heal_percent is the share of missing HP restored.
ftxui::Component MakeFloorTransitionScreen(int cleared_floor, bool final_floor,
                                           std::function<void()> on_continue,
                                           int heal_percent = 100);
