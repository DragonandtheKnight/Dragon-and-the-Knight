#include "ui/shop_screen.h"

#include <string>
#include <utility>
#include <vector>

#include "card/card.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "gtest/gtest.h"
#include "level/shop.h"
#include "player/player.h"
#include "ui/screen_text.h"

namespace {

Card Named(const std::string& name) {
  return Card(name, "A card.", CardRarity::kCommon, CardType::kAttack, 1, 1);
}

class ShopScreenTest : public testing::Test {
 protected:
  ShopScreenTest()
      : player_("Knight", 50, 1),
        shop_(3, {Named("Axe"), Named("Bow"), Named("Club")}, {30, 50, 75}) {
    player_.GainGold(40);
    ShopScreenActions actions;
    actions.on_buy_card = [this](int index) { bought_.push_back(index); };
    actions.on_buy_heal = [this] { ++heals_; };
    actions.on_leave = [this] { ++leaves_; };
    actions.on_open_backpack = [this] { ++backpacks_; };
    screen_ = MakeShopScreen(player_, shop_, 1, std::move(actions));
  }

  Player player_;
  Shop shop_;
  std::vector<int> bought_;
  int heals_ = 0;
  int leaves_ = 0;
  int backpacks_ = 0;
  ftxui::Component screen_;
};

}  // namespace

TEST_F(ShopScreenTest, ShowsEveryCardWithItsPriceAndTheGold) {
  EXPECT_TRUE(Shows(screen_, "Shop"));
  EXPECT_TRUE(Shows(screen_, "Gold 40"));
  EXPECT_TRUE(Shows(screen_, "Axe"));
  EXPECT_TRUE(Shows(screen_, "30 gold"));
  EXPECT_TRUE(Shows(screen_, "Club"));
  EXPECT_TRUE(Shows(screen_, "75 gold"));
  EXPECT_TRUE(Shows(screen_, "Heal"));
}

TEST_F(ShopScreenTest, ClickingACardBuysIt) {
  ASSERT_TRUE(Click(screen_, "Bow"));

  ASSERT_EQ(bought_.size(), 1u);
  EXPECT_EQ(bought_[0], 1);
}

TEST_F(ShopScreenTest, EnterBuysTheFocusedCard) {
  Press(screen_, ftxui::Event::Return);

  ASSERT_EQ(bought_.size(), 1u);
  EXPECT_EQ(bought_[0], 0);
}

TEST_F(ShopScreenTest, SoldOutCardIsMarkedAndCannotBeSelected) {
  ASSERT_TRUE(shop_.Buy(player_, 0));
  EXPECT_TRUE(Shows(screen_, "Axe"));
  EXPECT_TRUE(Shows(screen_, "Sold out"));

  Click(screen_, "Axe");
  EXPECT_TRUE(bought_.empty());
  ASSERT_TRUE(Click(screen_, "Bow"));
  EXPECT_EQ(bought_, std::vector<int>{1});
}

TEST_F(ShopScreenTest, HealButtonBuysHealing) {
  ASSERT_TRUE(Click(screen_, "Heal"));
  EXPECT_EQ(heals_, 1);
}

TEST_F(ShopScreenTest, EscapeAndLeaveButtonLeave) {
  Press(screen_, ftxui::Event::Escape);
  ASSERT_TRUE(Click(screen_, "Leave"));
  EXPECT_EQ(leaves_, 2);
}

TEST_F(ShopScreenTest, BackpackByKeyAndButton) {
  Press(screen_, ftxui::Event::Character('b'));
  ASSERT_TRUE(Click(screen_, "Backpack"));
  EXPECT_EQ(backpacks_, 2);
}

TEST_F(ShopScreenTest, RedrawShowsTheGoldLeft) {
  ASSERT_TRUE(player_.SpendGold(30));
  EXPECT_TRUE(Shows(screen_, "Gold 10"));
}

TEST_F(ShopScreenTest, EmptyShopReportsNoCardsAndStillOffersHealing) {
  Shop shop(1, {}, {});
  auto screen = MakeShopScreen(player_, shop, 1, {});

  EXPECT_TRUE(Shows(screen, "No cards for sale."));
  EXPECT_TRUE(Shows(screen, "Heal 15 HP"));
}
