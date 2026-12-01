#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "combat/combat_log.h"
#include "ftxui/component/component_base.hpp"

class Combat;

struct CombatLogSnapshot {
  CombatLog log;
  // Indexed by the original zero-based enemy slot. Empty slots have no name.
  std::vector<std::string> enemy_names;
};

CombatLogSnapshot CaptureCombatLogSnapshot(const Combat& combat);

// The log must outlive the view. The resolver receives a zero-based slot.
ftxui::Component MakeCombatLogView(const CombatLog& log,
                                   std::function<std::string(int)> enemy_name);

// Adds a read-only log to a result screen without replacing its state.
ftxui::Component WithPostBattleLog(
    ftxui::Component result, std::shared_ptr<const CombatLogSnapshot> snapshot);
