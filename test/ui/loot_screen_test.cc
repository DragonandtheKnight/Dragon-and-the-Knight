#include "ui/loot_screen.h"

#include <string>
#include <utility>
#include <vector>

#include "card/card.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "gtest/gtest.h"
#include "ui/screen_text.h"

namespace {

Card Named(const std::string& name) {
  return Card(name, "A card.", CardRarity::kCommon, CardType::kAttack, 1, 1);
}

class LootScreenTest : public testing::Test {
 protected:
  LootScreenTest() : cards_({Named("Axe"), Named("Bow"), Named("Club")}) {
    LootScreenActions actions;
    actions.on_take_card = [this](int index) { taken_.push_back(index); };
    actions.on_skip = [this] { ++skips_; };
    actions.on_open_backpack = [this] { ++backpacks_; };
    screen_ = MakeLootScreen(25, cards_, std::move(actions));
  }

  std::vector<Card> cards_;
  std::vector<int> taken_;
  int skips_ = 0;
  int backpacks_ = 0;
  ftxui::Component screen_;
};

}  // namespace

TEST_F(LootScreenTest, ShowsTheGoldAndEveryCard) {
  EXPECT_TRUE(Shows(screen_, "Victory!"));
  EXPECT_TRUE(Shows(screen_, "You gain 25 gold."));
  EXPECT_TRUE(Shows(screen_, "Axe"));
  EXPECT_TRUE(Shows(screen_, "Bow"));
  EXPECT_TRUE(Shows(screen_, "Club"));
  EXPECT_TRUE(Shows(screen_, "Skip"));
}

TEST_F(LootScreenTest, ClickingACardTakesIt) {
  ASSERT_TRUE(Click(screen_, "Club"));

  ASSERT_EQ(taken_.size(), 1u);
  EXPECT_EQ(taken_[0], 2);
}

TEST_F(LootScreenTest, EnterTakesTheFocusedCard) {
  Press(screen_, ftxui::Event::ArrowRight);
  Press(screen_, ftxui::Event::Return);

  ASSERT_EQ(taken_.size(), 1u);
  EXPECT_EQ(taken_[0], 1);
}

TEST_F(LootScreenTest, SkipByKeyAndButton) {
  Press(screen_, ftxui::Event::Character('s'));
  ASSERT_TRUE(Click(screen_, "Skip"));

  EXPECT_EQ(skips_, 2);
  EXPECT_TRUE(taken_.empty());
}

TEST_F(LootScreenTest, WithoutCardsTheButtonContinues) {
  cards_.clear();

  EXPECT_TRUE(Shows(screen_, "Continue"));
  EXPECT_FALSE(Shows(screen_, "Axe"));
  ASSERT_TRUE(Click(screen_, "Continue"));
  EXPECT_EQ(skips_, 1);
}

TEST_F(LootScreenTest, BackpackByKey) {
  Press(screen_, ftxui::Event::Character('b'));
  EXPECT_EQ(backpacks_, 1);
}
