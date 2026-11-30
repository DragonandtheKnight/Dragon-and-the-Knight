#pragma once

#include <functional>

#include "ftxui/component/component_base.hpp"

// Shown after the boss of cleared_floor is beaten. On the final floor,
// continuing ends the run.
ftxui::Component MakeFloorTransitionScreen(int cleared_floor, bool final_floor,
                                           std::function<void()> on_continue);
