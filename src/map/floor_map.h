#pragma once

#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "enemy/enemy_type.h"
#include "game/rng.h"
#include "level/level.h"
#include "level/level_type.h"

// One enemy of an encounter: which variant it is and its level. It is a plain
// value with no combat state, so whoever starts the battle builds the Enemy.
struct EnemySpec {
  EnemyType type;
  int level;
};

class FloorMap {
 public:
  using LevelFactory =
      std::function<std::unique_ptr<Level>(int, LevelType, bool)>;

  static constexpr int kRows = 4;
  static constexpr int kColumns = 5;
  static constexpr int kRemovedLevels = 5;
  static constexpr int kMinLevelsPerColumn = 2;
  static constexpr int kMinExtraPaths = 1;
  static constexpr int kMaxExtraPaths = 3;
  static constexpr int kMinVerticalPaths = 1;
  static constexpr int kMaxVerticalPaths = 3;
  static constexpr int kStartId = 0;
  static constexpr int kBossId = kRows * kColumns + 1;
  static constexpr int kMinFloor = 1;
  static constexpr int kMaxFloor = 3;
  static constexpr int kMinEnemies = 2;
  static constexpr int kMaxEnemies = 4;
  // The total difficulty of an encounter is from column + 2 * floor to that
  // plus kDifficultySpread, counting columns and floors from 1.
  static constexpr int kDifficultySpread = 2;

  // Builds the layout and the encounters of floor 1.
  void GenerateMap(const LevelFactory& make_level, Rng& rng);
  // Builds the layout, then the encounter of every ordinary combat level.
  // Throws std::invalid_argument unless floor is from kMinFloor to kMaxFloor.
  // If it throws, the map keeps what it had before the call.
  void GenerateMap(const LevelFactory& make_level, Rng& rng, int floor);
  void DisplayPaths() const;
  std::vector<int> GetAvailablePaths() const;
  bool MoveTo(int id);
  Level* GetCurrentLevel() const;

  Level* GetLevel(int id) const;
  std::vector<int> GetColumn(int column) const;
  bool IsExtraPath(int from, int to) const;
  bool IsVerticalPath(int from, int to) const;
  bool IsVisited(int id) const;
  // The enemies of level id in battle order. Empty for a level that is not an
  // ordinary combat level. Throws std::out_of_range if id is not on the map.
  const std::vector<EnemySpec>& GetEncounter(int id) const;

  static int GridId(int column, int row);
  static int ColumnOf(int id);
  static int RowOf(int id);

 private:
  std::vector<std::unique_ptr<Level>> levels_;
  std::vector<std::pair<int, int>> extra_paths_;
  std::vector<std::pair<int, int>> vertical_paths_;
  std::vector<bool> visited_;
  std::vector<std::vector<EnemySpec>> encounters_ =
      std::vector<std::vector<EnemySpec>>(kBossId + 1);
  int current_level_id_ = kStartId;
};
