#include "ui/map_screen.h"

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/canvas.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/color.hpp"
#include "level/level.h"
#include "level/level_type.h"
#include "map/floor_map.h"
#include "player/player.h"
#include "ui/map_lines.h"
#include "ui/widgets.h"

namespace {

constexpr int kNodeWidth = 8;
// Width in cells of the gap where the routes between two columns are drawn.
constexpr int kGapWidth = 6;

// Ordered by drawing priority: where routes overlap, the later style wins.
enum class RouteStyle { kUnexplored, kTravelled, kReachable, kChosen };

std::string LetterOf(int id) {
  if (id == FloorMap::kBossId) {
    return "Boss";
  }
  return std::string(1, static_cast<char>('A' + id - 1));
}

std::string TypeName(const Level& level) {
  if (level.IsFinalLevel()) {
    return "Dragon";
  }
  switch (level.GetType()) {
    case LevelType::kCombat:
      return "Battle";
    case LevelType::kShop:
      return "Shop";
    case LevelType::kRest:
      return "Rest";
    case LevelType::kEvent:
      return "Event";
    case LevelType::kEntertainment:
      return "Dice";
  }
  return "";
}

std::string Describe(const Level& level) {
  if (level.IsFinalLevel()) {
    return "The dragon guards the end of the floor.";
  }
  switch (level.GetType()) {
    case LevelType::kCombat:
      return "Fight enemies for gold and a card.";
    case LevelType::kShop:
      return "Spend gold on cards or healing.";
    case LevelType::kRest:
      return "Rest by the campfire to recover HP.";
    case LevelType::kEvent:
      return "A random encounter. Choose what to do.";
    case LevelType::kEntertainment:
      return "Pay gold to roll a die for a prize.";
  }
  return "";
}

// A same-column link has no room for a curve, so the node is marked instead.
bool HasVerticalLink(const FloorMap& map, int id) {
  if (id == FloorMap::kBossId) {
    return false;
  }
  for (int other : map.GetColumn(FloorMap::ColumnOf(id))) {
    if (other != id && map.IsVerticalPath(id, other)) {
      return true;
    }
  }
  return false;
}

ftxui::Element NodeBox(const FloorMap& map, int id, const std::string& title,
                       bool focused) {
  const Level& level = *map.GetLevel(id);
  const std::string mark = HasVerticalLink(map, id) ? " |" : "";
  return ftxui::window(ftxui::text(title),
                       ftxui::vbox({
                           ftxui::text(LetterOf(id) + mark) | ftxui::bold,
                           ftxui::text(TypeName(level)),
                       }),
                       focused ? ftxui::DOUBLE : ftxui::ROUNDED);
}

ftxui::Color ColorOf(RouteStyle style) {
  switch (style) {
    case RouteStyle::kUnexplored:
      return ftxui::Color::GrayDark;
    case RouteStyle::kTravelled:
      return ftxui::Color::Green;
    case RouteStyle::kReachable:
      return ftxui::Color::Cyan;
    case RouteStyle::kChosen:
      return ftxui::Color::White;
  }
  return ftxui::Color::Default;
}

// The routes from column to the next column, curved in braille dots.
ftxui::Element Routes(const FloorMap& map, int column,
                      const std::vector<int>& paths, int chosen) {
  struct Route {
    int from_row;
    int to_row;
    RouteStyle style;
  };
  std::vector<Route> routes;
  for (const auto& [from, to] : map_lines::RoutesLeaving(map, column)) {
    RouteStyle style = RouteStyle::kUnexplored;
    const bool reachable =
        map.GetCurrentLevel() == map.GetLevel(from) &&
        std::find(paths.begin(), paths.end(), to) != paths.end();
    if (reachable) {
      style = to == chosen ? RouteStyle::kChosen : RouteStyle::kReachable;
    } else if (map.IsVisited(from) && map.IsVisited(to)) {
      style = RouteStyle::kTravelled;
    }
    routes.push_back({map_lines::RowOf(from), map_lines::RowOf(to), style});
  }
  std::stable_sort(
      routes.begin(), routes.end(),
      [](const Route& a, const Route& b) { return a.style < b.style; });

  const int width = kGapWidth * map_lines::kDotsPerCellX;
  ftxui::Canvas dots(width, FloorMap::kRows * map_lines::kNodeHeight *
                                map_lines::kDotsPerCellY);
  for (const Route& route : routes) {
    const std::vector<map_lines::DotPoint> points =
        map_lines::CurvePoints(width, map_lines::AnchorY(route.from_row),
                               map_lines::AnchorY(route.to_row));
    for (size_t i = 0; i + 1 < points.size(); ++i) {
      dots.DrawPointLine(points[i].x, points[i].y, points[i + 1].x,
                         points[i + 1].y, ColorOf(route.style));
    }
  }
  return ftxui::canvas(std::move(dots));
}

// The levels drawn left to right: the grid columns, then the boss.
std::vector<std::vector<int>> ColumnsOf(const FloorMap& map) {
  std::vector<std::vector<int>> columns;
  for (int column = 0; column < FloorMap::kColumns; ++column) {
    columns.push_back(map.GetColumn(column));
  }
  columns.push_back({FloorMap::kBossId});
  return columns;
}

}  // namespace

ftxui::Component MakeMapScreen(const Player& player, const FloorMap& map,
                               int floor, MapScreenActions actions) {
  // Moving to a level leaves the map, so the paths stay fixed while this
  // screen is shown.
  const std::vector<int> paths = map.GetAvailablePaths();
  // Container::Vertical keeps the index of the focused path here.
  auto focused_path = std::make_shared<int>(0);

  auto enter = [on_enter = std::move(actions.on_enter_level)](int id) {
    if (on_enter) {
      on_enter(id);
    }
  };
  auto open_backpack = [on_open = std::move(actions.on_open_backpack)] {
    if (on_open) {
      on_open();
    }
  };

  ftxui::Components path_buttons;
  for (int i = 0; i < static_cast<int>(paths.size()); ++i) {
    const int id = paths[i];
    path_buttons.push_back(DrawnButton(
        [&map, id, i](bool focused) {
          return NodeBox(map, id, "[" + std::to_string(i + 1) + "]", focused) |
                 ftxui::color(ftxui::Color::Cyan) |
                 (focused ? ftxui::bold : ftxui::nothing);
        },
        [enter, id] { enter(id); }));
  }
  ftxui::Component backpack = ActionButton("Backpack", open_backpack);
  ftxui::Component path_list =
      ftxui::Container::Vertical(path_buttons, focused_path.get());
  ftxui::Component layout = ftxui::Container::Vertical({path_list, backpack});

  auto node = [&map, paths, path_buttons](int id) -> ftxui::Element {
    const auto path = std::find(paths.begin(), paths.end(), id);
    if (path != paths.end()) {
      return path_buttons[path - paths.begin()]->Render();
    }
    const Level* level = map.GetLevel(id);
    const bool current = map.GetCurrentLevel() == level;
    ftxui::Element box = NodeBox(map, id, current ? "here" : "", false);
    if (current) {
      return box | ftxui::color(ftxui::Color::Yellow);
    }
    if (map.IsVisited(id)) {
      return box | ftxui::color(ftxui::Color::Green) | ftxui::dim;
    }
    if (level->IsFinalLevel()) {
      return box | ftxui::color(ftxui::Color::Red);
    }
    return box | ftxui::dim;
  };

  ftxui::Component screen = ftxui::Renderer(layout, [=, &player, &map] {
    const int chosen =
        paths.empty() ? -1
                      : paths[std::clamp(*focused_path, 0,
                                         static_cast<int>(paths.size()) - 1)];

    ftxui::Elements columns;
    const std::vector<std::vector<int>> grid = ColumnsOf(map);
    for (int column = 0; column < static_cast<int>(grid.size()); ++column) {
      ftxui::Elements cells;
      for (int row = 0; row < FloorMap::kRows; ++row) {
        int id = -1;
        for (int candidate : grid[column]) {
          if (map_lines::RowOf(candidate) == row) {
            id = candidate;
          }
        }
        cells.push_back(
            (id < 0 ? ftxui::text("") : node(id)) |
            ftxui::size(ftxui::WIDTH, ftxui::EQUAL, kNodeWidth) |
            ftxui::size(ftxui::HEIGHT, ftxui::EQUAL, map_lines::kNodeHeight));
      }
      columns.push_back(ftxui::vbox(std::move(cells)));
      if (column + 1 < static_cast<int>(grid.size())) {
        columns.push_back(Routes(map, column, paths, chosen));
      }
    }

    ftxui::Element detail =
        ftxui::text("No path leads on from here.") | ftxui::dim;
    if (chosen >= 0) {
      const Level& level = *map.GetLevel(chosen);
      detail = ftxui::vbox({
          ftxui::text("Go to " + LetterOf(chosen) + " " + TypeName(level)) |
              ftxui::bold | ftxui::color(ftxui::Color::Cyan),
          ftxui::text(Describe(level)),
      });
    }

    return ftxui::vbox({
        RenderStatusBar(player, "Map", "Floor " + std::to_string(floor)),
        ftxui::separator(),
        ftxui::hbox(std::move(columns)) | ftxui::hcenter,
        ftxui::hbox({detail | ftxui::flex, backpack->Render()}),
        ftxui::hbox({
            ftxui::text("white") | ftxui::color(ftxui::Color::White),
            ftxui::text(" chosen route  "),
            ftxui::text("cyan") | ftxui::color(ftxui::Color::Cyan),
            ftxui::text(" can go  "),
            ftxui::text("green") | ftxui::color(ftxui::Color::Green),
            ftxui::text(" travelled  "),
            ftxui::text("|") | ftxui::bold,
            ftxui::text(" linked up or down"),
        }) | ftxui::dim,
        RenderKeyHints({{"Up/Down", "choose"},
                        {"Enter", "go"},
                        {"1-9", "go to path"},
                        {"b", "backpack"}}),
    });
  });

  return ftxui::CatchEvent(screen, [=](const ftxui::Event& event) {
    if (event == ftxui::Event::Character('b')) {
      open_backpack();
      return true;
    }
    if (event.is_character() && event.character().size() == 1) {
      const int number = event.character()[0] - '0';
      if (number >= 1 && number <= static_cast<int>(paths.size())) {
        enter(paths[number - 1]);
        return true;
      }
    }
    return false;
  });
}
