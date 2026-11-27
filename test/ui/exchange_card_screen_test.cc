#include "ui/exchange_card_screen.h"

#include <utility>
#include <vector>

#include "card/card.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "card/deck.h"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "gtest/gtest.h"
#include "ui/screen_text.h"
#include "ui/test_cards.h"

namespace {

class ExchangeCardScreenTest : public testing::Test {
 protected:
  ExchangeCardScreenTest()
      : new_card_("Heavy Slash", "Deal 12 damage.", CardRarity::kCommon,
                  CardType::kAttack, 2, 12),
        deck_(1) {
    for (const Card& card : TestDeck()) {
      deck_.AddCard(card);
    }
    ExchangeCardScreenActions actions;
    actions.on_exchange = [this](int index) { exchanged_.push_back(index); };
    actions.on_cancel = [this] { ++cancels_; };
    screen_ = MakeExchangeCardScreen(new_card_, deck_, std::move(actions));
  }

  Card new_card_;
  Deck deck_;
  std::vector<int> exchanged_;
  int cancels_ = 0;
  ftxui::Component screen_;
};

}  // namespace

TEST_F(ExchangeCardScreenTest, ShowsTheNewCardAndTheWholeDeck) {
  EXPECT_TRUE(Shows(screen_, "Heavy Slash"));
  EXPECT_TRUE(Shows(screen_, "Strike"));
  EXPECT_TRUE(Shows(screen_, "Guard"));
  EXPECT_TRUE(Shows(screen_, "First Aid"));
  EXPECT_TRUE(Shows(screen_, " 8 "));
}

TEST_F(ExchangeCardScreenTest, ClickingADeckCardReplacesIt) {
  ASSERT_TRUE(Click(screen_, "First Aid"));

  ASSERT_EQ(exchanged_.size(), 1u);
  EXPECT_EQ(exchanged_[0], 7);
}

TEST_F(ExchangeCardScreenTest, ArrowsAndEnterChooseACard) {
  Press(screen_, ftxui::Event::ArrowDown);
  Press(screen_, ftxui::Event::ArrowRight);
  Press(screen_, ftxui::Event::Return);

  ASSERT_EQ(exchanged_.size(), 1u);
  EXPECT_EQ(exchanged_[0], 5);
}

TEST_F(ExchangeCardScreenTest, EscapeAndCancelButtonCancel) {
  Press(screen_, ftxui::Event::Escape);
  ASSERT_TRUE(Click(screen_, "Cancel"));

  EXPECT_EQ(cancels_, 2);
  EXPECT_TRUE(exchanged_.empty());
}
