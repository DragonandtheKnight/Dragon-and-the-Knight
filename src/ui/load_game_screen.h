#pragma once

#include <functional>

#include "ftxui/component/component_base.hpp"

// The game does not save runs yet, so there is never a run to load.
ftxui::Component MakeLoadGameScreen(std::function<void()> on_back);
