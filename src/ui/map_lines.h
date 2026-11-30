#pragma once

#include <utility>
#include <vector>

class FloorMap;

// Geometry of the routes drawn between map columns in braille dots. Each
// terminal cell holds 2 x 4 dots, so curves run at that finer resolution.
namespace map_lines {

constexpr int kDotsPerCellX = 2;
constexpr int kDotsPerCellY = 4;
// Every node box is this many lines tall, and the rows touch.
constexpr int kNodeHeight = 4;
// Routes leave and enter a node on its label line.
constexpr int kAnchorLine = 1;
// The boss is drawn in this row of the last column.
constexpr int kBossRow = 1;

// The (from, to) routes from grid column `column` to the next column, or to
// the boss from the last grid column. Same-column links are not included.
std::vector<std::pair<int, int>> RoutesLeaving(const FloorMap& map, int column);

// The row a level is drawn in.
int RowOf(int id);

// Dot-space y of a row's anchor line.
int AnchorY(int row);

struct DotPoint {
  int x;
  int y;
};

// One sample per dot column of a smooth S-curve from (0, from_y) to
// (width - 1, to_y): flat at both ends, steepest in the middle.
std::vector<DotPoint> CurvePoints(int width, int from_y, int to_y);

}  // namespace map_lines
