#include "ui/map_lines.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "game/difficulty.h"
#include "game/game.h"
#include "gtest/gtest.h"
#include "level/level.h"
#include "map/floor_map.h"

TEST(MapLinesTest, CurveStartsAndEndsOnTheAnchors) {
  const std::vector<map_lines::DotPoint> points =
      map_lines::CurvePoints(12, 6, 38);

  ASSERT_EQ(points.size(), 12u);
  EXPECT_EQ(points.front().x, 0);
  EXPECT_EQ(points.front().y, 6);
  EXPECT_EQ(points.back().x, 11);
  EXPECT_EQ(points.back().y, 38);
}

TEST(MapLinesTest, CurveNeverTurnsBack) {
  const std::vector<map_lines::DotPoint> down =
      map_lines::CurvePoints(12, 6, 38);
  const std::vector<map_lines::DotPoint> up = map_lines::CurvePoints(12, 38, 6);

  for (size_t i = 1; i < down.size(); ++i) {
    EXPECT_GE(down[i].y, down[i - 1].y);
    EXPECT_LE(up[i].y, up[i - 1].y);
  }
}

TEST(MapLinesTest, CurveIsFlatAtBothEnds) {
  const std::vector<map_lines::DotPoint> points =
      map_lines::CurvePoints(12, 0, 40);

  EXPECT_LT(points[1].y - points[0].y, points[6].y - points[5].y);
  EXPECT_LT(points[11].y - points[10].y, points[6].y - points[5].y);
}

TEST(MapLinesTest, StraightRouteStaysOnItsRow) {
  for (const map_lines::DotPoint& point : map_lines::CurvePoints(12, 22, 22)) {
    EXPECT_EQ(point.y, 22);
  }
}

TEST(MapLinesTest, AnchorsAreOneNodeApart) {
  EXPECT_EQ(map_lines::AnchorY(1) - map_lines::AnchorY(0),
            map_lines::kNodeHeight * map_lines::kDotsPerCellY);
}

TEST(MapLinesTest, BossIsDrawnInItsOwnRow) {
  EXPECT_EQ(map_lines::RowOf(FloorMap::kBossId), map_lines::kBossRow);
  EXPECT_EQ(map_lines::RowOf(FloorMap::GridId(2, 3)), 3);
}

TEST(MapLinesTest, RoutesLeadOnlyToTheNextColumn) {
  Game game(Difficulty::kSimple, 11);
  const FloorMap& map = game.GetMap();

  for (int column = 0; column < FloorMap::kColumns; ++column) {
    for (const auto& [from, to] : map_lines::RoutesLeaving(map, column)) {
      EXPECT_EQ(FloorMap::ColumnOf(from), column);
      if (to == FloorMap::kBossId) {
        EXPECT_EQ(column, FloorMap::kColumns - 1);
      } else {
        EXPECT_EQ(FloorMap::ColumnOf(to), column + 1);
      }
      EXPECT_TRUE(map.GetLevel(from)->IsConnectedTo(to));
    }
  }
}

TEST(MapLinesTest, EveryForwardConnectionHasARoute) {
  Game game(Difficulty::kSimple, 11);
  const FloorMap& map = game.GetMap();

  for (int column = 0; column < FloorMap::kColumns; ++column) {
    const std::vector<std::pair<int, int>> routes =
        map_lines::RoutesLeaving(map, column);
    for (int from : map.GetColumn(column)) {
      for (int to : map.GetLevel(from)->GetConnections()) {
        if (map.IsVerticalPath(from, to)) {
          continue;
        }
        EXPECT_NE(
            std::find(routes.begin(), routes.end(), std::make_pair(from, to)),
            routes.end())
            << from << " -> " << to;
      }
    }
  }
}
