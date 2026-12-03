#include "ui/floor_transition_screen.h"

#include <string>

#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/screen/screen.hpp"
#include "gtest/gtest.h"
#include "ui/screen_text.h"

namespace {

// Paragraph elements separate words with flexbox gaps whose cells stay empty,
// so collapse empty cells and spaces inside the border into single spaces.
std::string InnerText(const ftxui::Component& component) {
  const ftxui::Screen screen = Draw(component);
  std::string text;
  bool in_space = true;
  for (int y = 1; y + 1 < screen.dimy(); ++y) {
    for (int x = 1; x + 1 < screen.dimx(); ++x) {
      const std::string& cell = screen.CellAt(x, y).character;
      if (cell.empty() || cell == " ") {
        if (!in_space) {
          text += ' ';
          in_space = true;
        }
      } else {
        text += cell;
        in_space = false;
      }
    }
    if (!in_space) {
      text += ' ';
      in_space = true;
    }
  }
  return text;
}

}  // namespace

TEST(FloorTransitionScreenTest, NamesTheClearedAndTheNextFloor) {
  ftxui::Component screen = MakeFloorTransitionScreen(1, false, {});

  EXPECT_TRUE(Shows(screen, "Floor 1 Cleared"));
  EXPECT_TRUE(Shows(screen, "floor 2"));
  EXPECT_TRUE(Shows(screen, "HP fully restored."));
}

TEST(FloorTransitionScreenTest, ShowsOnlyTheClearedFloorsStory) {
  const std::string first = InnerText(MakeFloorTransitionScreen(1, false, {}));
  const std::string second = InnerText(MakeFloorTransitionScreen(2, false, {}));
  const std::string third = InnerText(MakeFloorTransitionScreen(3, true, {}));

  EXPECT_NE(first.find("The young dragon falls, its last breath fading"),
            std::string::npos);
  EXPECT_NE(first.find("Something larger is waiting ahead."),
            std::string::npos);
  EXPECT_NE(second.find("The adult dragon crashes to the ground"),
            std::string::npos);
  EXPECT_NE(second.find("You will have to go in."), std::string::npos);
  EXPECT_NE(third.find("The Dragon King's final roar fades"),
            std::string::npos);
  EXPECT_NE(third.find("turn toward the long road home."), std::string::npos);

  EXPECT_EQ(first.find("The adult dragon crashes"), std::string::npos);
  EXPECT_EQ(second.find("The Dragon King's final roar fades"),
            std::string::npos);
  EXPECT_EQ(third.find("The young dragon falls"), std::string::npos);
}

TEST(FloorTransitionScreenTest, FinalFloorEndsTheJourney) {
  ftxui::Component screen = MakeFloorTransitionScreen(3, true, {});

  EXPECT_TRUE(Shows(screen, "Floor 3 Cleared"));
  EXPECT_TRUE(Shows(screen, "journey ends"));
  EXPECT_TRUE(Shows(screen, "HP fully restored."));
}

TEST(FloorTransitionScreenTest, ShowsAPartialHeal) {
  ftxui::Component screen = MakeFloorTransitionScreen(1, false, {}, 50);

  EXPECT_TRUE(Shows(screen, "50% of missing HP restored."));
  EXPECT_FALSE(Shows(screen, "HP fully restored."));
}

TEST(FloorTransitionScreenTest, EnterAndClickContinue) {
  int continues = 0;
  ftxui::Component screen =
      MakeFloorTransitionScreen(1, false, [&continues] { ++continues; });

  Press(screen, ftxui::Event::Return);
  ASSERT_TRUE(Click(screen, "Continue"));
  EXPECT_EQ(continues, 2);
}
