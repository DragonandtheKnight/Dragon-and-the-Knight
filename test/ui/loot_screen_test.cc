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
    offer_.picks_left = 1;
    LootScreenActions actions;
    actions.on_take_card = [this](int index) { taken_.push_back(index); };
    actions.on_take_recovery = [this] { ++recoveries_; };
    actions.on_skip = [this] { ++skips_; };
    actions.on_open_backpack = [this] { ++backpacks_; };
    screen_ = MakeLootScreen(25, cards_, offer_, std::move(actions));
  }

  std::vector<Card> cards_;
  LootOffer offer_;
  std::vector<int> taken_;
  int recoveries_ = 0;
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

TEST_F(LootScreenTest, LongCardsFitInAnEightyColumnTerminal) {
  cards_ = {
      Card("Continued Healing", "Heal 3 HP each round for 4 rounds.",
           CardRarity::kRare, CardType::kHeal, 2, 3),
      Card("Defense Potion", "Gain 4 shield each round for 5 rounds.",
           CardRarity::kRare, CardType::kDefense, 2, 4),
      Card("Continued Damage",
           "Deal 3 damage to all enemies each round for 3 rounds.",
           CardRarity::kRare, CardType::kAttack, 2, 3),
  };

  const ftxui::Screen screen = Draw(screen_);
  SCOPED_TRACE(PlainText(screen));
  for (const Card& card : cards_) {
    const auto name = FindText(screen, card.GetName());
    ASSERT_TRUE(name.has_value()) << card.GetName();
    bool has_description_end = false;
    bool has_rarity = false;
    for (int y = name->y + 1; y < screen.dimy(); ++y) {
      const auto& edge = screen.CellAt(name->x - 1, y).character;
      if (edge != "\u2502" && edge != "\u2551") {
        break;
      }
      std::string line;
      for (int x = name->x; x < screen.dimx(); ++x) {
        const auto& glyph = screen.CellAt(x, y).character;
        if (glyph == edge) {
          break;
        }
        line += glyph;
      }
      has_description_end |= line.find("rounds.") != std::string::npos;
      if (line.find("Rare") != std::string::npos) {
        has_rarity = true;
        break;
      }
    }
    EXPECT_TRUE(has_description_end) << card.GetName();
    EXPECT_TRUE(has_rarity) << card.GetName();
  }
  EXPECT_TRUE(FindText(screen, "Skip").has_value());
  EXPECT_TRUE(FindText(screen, "Backpack").has_value());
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

TEST_F(LootScreenTest, NoRecoveryUnlessOffered) {
  EXPECT_FALSE(Shows(screen_, "Max HP"));
  EXPECT_FALSE(Shows(screen_, "Heal"));
  Press(screen_, ftxui::Event::Character('r'));
  EXPECT_EQ(recoveries_, 0);
}

TEST_F(LootScreenTest, MaxHpRecoveryIsTheThirdCard) {
  cards_ = {Named("Axe"), Named("Bow")};
  offer_.recovery = true;
  offer_.recovery_raises_max_hp = true;
  offer_.recovery_amount = 5;

  EXPECT_TRUE(Shows(screen_, "Take one card or the recovery, or skip."));
  EXPECT_TRUE(Shows(screen_, "Vitality"));
  EXPECT_TRUE(Shows(screen_, "Reward"));
  ASSERT_TRUE(Click(screen_, "Vitality"));
  Press(screen_, ftxui::Event::Character('r'));
  EXPECT_EQ(recoveries_, 2);
  EXPECT_TRUE(taken_.empty());
}

TEST_F(LootScreenTest, ArrowsReachTheRecoveryAfterTheCards) {
  cards_ = {Named("Axe"), Named("Bow")};
  offer_.recovery = true;
  offer_.recovery_amount = 15;

  Press(screen_, ftxui::Event::ArrowRight);
  Press(screen_, ftxui::Event::ArrowRight);
  Press(screen_, ftxui::Event::Return);

  EXPECT_EQ(recoveries_, 1);
  EXPECT_TRUE(taken_.empty());
}

TEST_F(LootScreenTest, HealRecoveryShowsTheAmount) {
  cards_ = {Named("Axe"), Named("Bow")};
  offer_.recovery = true;
  offer_.recovery_amount = 15;

  EXPECT_TRUE(Shows(screen_, "Recovery"));
  // Paragraph words are drawn apart, so look for them one at a time.
  EXPECT_TRUE(Shows(screen_, "Heal"));
  EXPECT_TRUE(Shows(screen_, "15"));
  EXPECT_FALSE(Shows(screen_, "Vitality"));
}

TEST_F(LootScreenTest, RecoveryCardFitsBesideTwoCards) {
  cards_ = {
      Card("Continued Damage",
           "Deal 3 damage to all enemies each round for 4 rounds.",
           CardRarity::kRare, CardType::kAttack, 1, 3),
      Card("Golden Apple",
           "Gain 10 shield and heal 10 HP, then heal 5 HP each round for 3 "
           "rounds.",
           CardRarity::kVeryRare, CardType::kHeal, 2, 10),
  };
  offer_.recovery = true;
  offer_.recovery_raises_max_hp = true;
  offer_.recovery_amount = 5;

  const ftxui::Screen screen = Draw(screen_);
  SCOPED_TRACE(PlainText(screen));
  const auto first = FindText(screen, "Continued Damage");
  const auto tile = FindText(screen, "Vitality");
  ASSERT_TRUE(first.has_value());
  ASSERT_TRUE(tile.has_value());
  EXPECT_EQ(first->y, tile->y);
  EXPECT_TRUE(FindText(screen, "Reward").has_value());
}

TEST_F(LootScreenTest, BossLootShowsFiveCardsAndThePicksLeft) {
  cards_ = {Named("Axe"), Named("Bow"), Named("Club"), Named("Dart"),
            Named("Edge")};
  offer_.picks_left = 2;

  EXPECT_TRUE(Shows(screen_, "Take up to 2 cards into your deck, or skip."));
  for (const Card& card : cards_) {
    EXPECT_TRUE(Shows(screen_, card.GetName())) << card.GetName();
  }
  // One row keeps room for the buttons below in a 24 row terminal.
  const ftxui::Screen screen = Draw(screen_);
  const auto first = FindText(screen, "Axe");
  const auto last = FindText(screen, "Edge");
  ASSERT_TRUE(first.has_value() && last.has_value());
  EXPECT_EQ(first->y, last->y);
  ASSERT_TRUE(Click(screen_, "Edge"));
  ASSERT_EQ(taken_.size(), 1u);
  EXPECT_EQ(taken_[0], 4);
}
