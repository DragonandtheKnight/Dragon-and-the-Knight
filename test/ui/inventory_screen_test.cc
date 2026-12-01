#include "ui/inventory_screen.h"

#include "card/card.h"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "gtest/gtest.h"
#include "player/player.h"
#include "ui/screen_text.h"
#include "ui/test_cards.h"

namespace {

class InventoryScreenTest : public testing::Test {
 protected:
  InventoryScreenTest() : player_("Knight", 50, 1) {
    for (const Card& card : TestDeck()) {
      player_.GetDeck().AddCard(card);
    }
    player_.GainGold(12);
    screen_ = MakeInventoryScreen(player_, [this] { ++backs_; });
  }

  Player player_;
  int backs_ = 0;
  ftxui::Component screen_;
};

}  // namespace

TEST_F(InventoryScreenTest, ShowsTheStatsAndTheWholeDeck) {
  EXPECT_TRUE(Shows(screen_, "Backpack"));
  EXPECT_TRUE(Shows(screen_, "HP 50/50"));
  EXPECT_TRUE(Shows(screen_, "Gold 12"));
  EXPECT_TRUE(Shows(screen_, "Max AP 10"));
  EXPECT_FALSE(Shows(screen_, "Max energy"));
  EXPECT_TRUE(Shows(screen_, "Deck (8 cards"));
  EXPECT_TRUE(Shows(screen_, "Strike"));
  EXPECT_TRUE(Shows(screen_, "First Aid"));
}

TEST_F(InventoryScreenTest, EscapeBAndButtonGoBack) {
  Press(screen_, ftxui::Event::Escape);
  Press(screen_, ftxui::Event::Character('b'));
  Press(screen_, ftxui::Event::Return);
  EXPECT_EQ(backs_, 3);
}

TEST(InventoryScreenNoActionTest, BackWithoutCallbackDoesNothing) {
  Player player("Knight", 50, 1);
  ftxui::Component screen = MakeInventoryScreen(player, {});
  EXPECT_NO_THROW(Press(screen, ftxui::Event::Escape));
}
