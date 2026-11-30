#include "ui/map_lines.h"

#include <cmath>
#include <utility>
#include <vector>

#include "level/level.h"
#include "map/floor_map.h"

namespace map_lines {

std::vector<std::pair<int, int>> RoutesLeaving(const FloorMap& map,
                                               int column) {
  std::vector<std::pair<int, int>> routes;
  for (int from : map.GetColumn(column)) {
    for (int to : map.GetLevel(from)->GetConnections()) {
      const bool next_column = to == FloorMap::kBossId
                                   ? column == FloorMap::kColumns - 1
                                   : FloorMap::ColumnOf(to) == column + 1;
      if (next_column) {
        routes.emplace_back(from, to);
      }
    }
  }
  return routes;
}

int RowOf(int id) {
  return id == FloorMap::kBossId ? kBossRow : FloorMap::RowOf(id);
}

int AnchorY(int row) {
  return (row * kNodeHeight + kAnchorLine) * kDotsPerCellY + kDotsPerCellY / 2;
}

std::vector<DotPoint> CurvePoints(int width, int from_y, int to_y) {
  std::vector<DotPoint> points;
  for (int x = 0; x < width; ++x) {
    const double t = width > 1 ? static_cast<double>(x) / (width - 1) : 1.0;
    const double eased = t * t * (3.0 - 2.0 * t);
    points.push_back(
        {x, from_y + static_cast<int>(std::lround(eased * (to_y - from_y)))});
  }
  return points;
}

}  // namespace map_lines
