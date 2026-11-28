#include "level/combat_level.h"

#include "level/level_type.h"

CombatLevel::CombatLevel(int id, bool is_final_level)
    : Level(id, LevelType::kCombat, is_final_level) {}

void CombatLevel::Enter(Player& player) { (void)player; }
