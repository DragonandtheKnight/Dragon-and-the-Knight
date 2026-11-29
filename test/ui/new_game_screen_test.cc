#include "ui/new_game_screen.h"

#include <utility>

#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "game/difficulty.h"
#include "gtest/gtest.h"
#include "ui/screen_text.h"

namespace {

class NewGameScreenTest : public testing::Test {
 protected:
  NewGameScreenTest() {
    NewGameScreenActions actions;
    actions.on_start = [this] { ++starts_; };
    actions.on_back = [this] { ++backs_; };
    screen_ = MakeNewGameScreen(Difficulty::kHard, std::move(actions));
  }

  int starts_ = 0;
  int backs_ = 0;
  ftxui::Component screen_;
};

}  // namespace

TEST_F(NewGameScreenTest, ShowsTheChosenDifficulty) {
  EXPECT_TRUE(Shows(screen_, "New Game"));
  EXPECT_TRUE(Shows(screen_, "Difficulty: Hard"));
}

TEST_F(NewGameScreenTest, StartIsFocusedFirst) {
  Press(screen_, ftxui::Event::Return);
  EXPECT_EQ(starts_, 1);
  EXPECT_EQ(backs_, 0);
}

TEST_F(NewGameScreenTest, BackByButtonAndEscape) {
  ASSERT_TRUE(Click(screen_, "Back"));
  Press(screen_, ftxui::Event::Escape);
  EXPECT_EQ(backs_, 2);
  EXPECT_EQ(starts_, 0);
}
