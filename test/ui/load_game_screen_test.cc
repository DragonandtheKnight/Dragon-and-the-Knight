#include "ui/load_game_screen.h"

#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "gtest/gtest.h"
#include "ui/screen_text.h"

TEST(LoadGameScreenTest, SaysThereIsNoSavedRun) {
  ftxui::Component screen = MakeLoadGameScreen({});
  EXPECT_TRUE(Shows(screen, "No saved run."));
}

TEST(LoadGameScreenTest, BackByButtonAndEscape) {
  int backs = 0;
  ftxui::Component screen = MakeLoadGameScreen([&backs] { ++backs; });

  ASSERT_TRUE(Click(screen, "Back"));
  Press(screen, ftxui::Event::Escape);
  EXPECT_EQ(backs, 2);
}
