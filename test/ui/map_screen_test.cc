#include "ui/map_screen.h"

#include <string>
#include <utility>
#include <vector>

#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/screen/screen.hpp"
#include "game/difficulty.h"
#include "game/game.h"
#include "gtest/gtest.h"
#include "map/floor_map.h"
#include "ui/screen_text.h"

namespace {

std::string LetterOf(int id) {
  return std::string(1, static_cast<char>('A' + id - 1));
}

std::string TitleOfPath(int index) {
  return "[" + std::to_string(index + 1) + "]";
}

class MapScreenTest : public testing::Test {
 protected:
  MapScreenTest() : game_(Difficulty::kSimple, 11) {
    MapScreenActions actions;
    actions.on_enter_level = [this](int id) { entered_.push_back(id); };
    actions.on_open_backpack = [this] { ++backpacks_; };
    screen_ =
        MakeMapScreen(game_.GetPlayer(), game_.GetMap(), 1, std::move(actions));
  }

  std::vector<int> Paths() const { return game_.GetMap().GetAvailablePaths(); }

  Game game_;
  std::vector<int> entered_;
  int backpacks_ = 0;
  ftxui::Component screen_;
};

}  // namespace

TEST_F(MapScreenTest, ShowsTheFloorTheBossAndEveryPath) {
  EXPECT_TRUE(Shows(screen_, "Floor 1"));
  EXPECT_TRUE(Shows(screen_, "Boss"));
  EXPECT_TRUE(Shows(screen_, "Dragon"));
  for (int i = 0; i < static_cast<int>(Paths().size()); ++i) {
    EXPECT_TRUE(Shows(screen_, TitleOfPath(i))) << i;
  }
}

TEST_F(MapScreenTest, RoutesAreDrawnInBrailleDots) {
  ftxui::Screen screen = Draw(screen_);
  int braille = 0;
  for (int y = 0; y < screen.dimy(); ++y) {
    for (int x = 0; x < screen.dimx(); ++x) {
      const std::string& cell = screen.CellAt(x, y).character;
      // U+2801 to U+28FF: a braille pattern with at least one dot.
      if (cell.size() == 3 && static_cast<unsigned char>(cell[0]) == 0xE2 &&
          static_cast<unsigned char>(cell[1]) >= 0xA0 &&
          static_cast<unsigned char>(cell[1]) <= 0xA3 && cell != "\u2800") {
        ++braille;
      }
    }
  }
  EXPECT_GT(braille, 0);
}

TEST_F(MapScreenTest, DescribesTheFocusedPath) {
  EXPECT_TRUE(Shows(screen_, "Go to " + LetterOf(Paths().front())));
}

TEST_F(MapScreenTest, EnterGoesToTheFocusedPath) {
  Press(screen_, ftxui::Event::Return);

  ASSERT_EQ(entered_.size(), 1u);
  EXPECT_EQ(entered_[0], Paths().front());
}

TEST_F(MapScreenTest, ArrowMovesToTheNextPath) {
  ASSERT_GE(Paths().size(), 2u);
  Press(screen_, ftxui::Event::ArrowDown);

  EXPECT_TRUE(Shows(screen_, "Go to " + LetterOf(Paths()[1])));
  Press(screen_, ftxui::Event::Return);
  ASSERT_EQ(entered_.size(), 1u);
  EXPECT_EQ(entered_[0], Paths()[1]);
}

TEST_F(MapScreenTest, NumberKeyGoesToThatPath) {
  Press(screen_, ftxui::Event::Character('2'));

  ASSERT_EQ(entered_.size(), 1u);
  EXPECT_EQ(entered_[0], Paths()[1]);
}

TEST_F(MapScreenTest, NumberPastThePathsDoesNothing) {
  Press(screen_, ftxui::Event::Character('9'));
  EXPECT_TRUE(entered_.empty());
}

TEST_F(MapScreenTest, ClickingAPathGoesThere) {
  const int last = static_cast<int>(Paths().size()) - 1;
  ASSERT_TRUE(Click(screen_, TitleOfPath(last)));

  ASSERT_EQ(entered_.size(), 1u);
  EXPECT_EQ(entered_[0], Paths().back());
}

TEST_F(MapScreenTest, LevelsOutOfReachCannotBeClicked) {
  ASSERT_TRUE(Click(screen_, "Dragon"));
  EXPECT_TRUE(entered_.empty());
}

TEST_F(MapScreenTest, BackpackByKeyAndButton) {
  Press(screen_, ftxui::Event::Character('b'));
  ASSERT_TRUE(Click(screen_, "Backpack"));

  EXPECT_EQ(backpacks_, 2);
}
