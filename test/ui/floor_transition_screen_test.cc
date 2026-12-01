#include "ui/floor_transition_screen.h"

#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "gtest/gtest.h"
#include "ui/screen_text.h"

TEST(FloorTransitionScreenTest, NamesTheClearedAndTheNextFloor) {
  ftxui::Component screen = MakeFloorTransitionScreen(1, false, {});

  EXPECT_TRUE(Shows(screen, "Floor 1 Cleared"));
  EXPECT_TRUE(Shows(screen, "floor 2"));
  EXPECT_TRUE(Shows(screen, "HP fully restored."));
}

TEST(FloorTransitionScreenTest, ShowsOnlyTheClearedFloorsStory) {
  const auto first = MakeFloorTransitionScreen(1, false, {});
  const auto second = MakeFloorTransitionScreen(2, false, {});
  const auto third = MakeFloorTransitionScreen(3, true, {});

  EXPECT_TRUE(Shows(first, "[Floor 1 story goes here.]"));
  EXPECT_TRUE(Shows(second, "[Floor 2 story goes here.]"));
  EXPECT_TRUE(Shows(third, "[Floor 3 story goes here.]"));
  EXPECT_FALSE(Shows(first, "[Floor 2 story goes here.]"));
  EXPECT_FALSE(Shows(second, "[Floor 3 story goes here.]"));
  EXPECT_FALSE(Shows(third, "[Floor 1 story goes here.]"));
}

TEST(FloorTransitionScreenTest, FinalFloorEndsTheJourney) {
  ftxui::Component screen = MakeFloorTransitionScreen(3, true, {});

  EXPECT_TRUE(Shows(screen, "Floor 3 Cleared"));
  EXPECT_TRUE(Shows(screen, "journey ends"));
  EXPECT_TRUE(Shows(screen, "HP fully restored."));
}

TEST(FloorTransitionScreenTest, EnterAndClickContinue) {
  int continues = 0;
  ftxui::Component screen =
      MakeFloorTransitionScreen(1, false, [&continues] { ++continues; });

  Press(screen, ftxui::Event::Return);
  ASSERT_TRUE(Click(screen, "Continue"));
  EXPECT_EQ(continues, 2);
}
