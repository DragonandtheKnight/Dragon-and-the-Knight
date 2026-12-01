#include "ui/widgets.h"

#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "card/card.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/screen/color.hpp"
#include "gtest/gtest.h"
#include "player/player.h"
#include "ui/screen_text.h"

TEST(RenderKeyHintsTest, ShowsEveryKeyWithItsAction) {
  ftxui::Screen screen =
      Draw(RenderKeyHints({{"e", "End turn"}, {"b", "Deck"}}));

  std::optional<CellPosition> end_turn = FindText(screen, "e End turn");
  std::optional<CellPosition> deck = FindText(screen, "b Deck");
  ASSERT_TRUE(end_turn.has_value());
  ASSERT_TRUE(deck.has_value());
  EXPECT_LT(end_turn->x, deck->x);
}

TEST(RenderKeyHintsTest, NoHintsDrawsNothing) {
  ftxui::Screen screen = Draw(RenderKeyHints({}));

  EXPECT_FALSE(FindText(screen, "e").has_value());
}

TEST(RenderKeyHintsTest, KeysAreBoldAndActionsAreNot) {
  ftxui::Screen screen = Draw(RenderKeyHints({{"e", "End turn"}}));
  std::optional<CellPosition> hint = FindText(screen, "e End turn");
  ASSERT_TRUE(hint.has_value());

  EXPECT_TRUE(screen.CellAt(hint->x, hint->y).bold);
  EXPECT_FALSE(screen.CellAt(hint->x + 2, hint->y).bold);
}

TEST(RenderStatusBarTest, ShowsThePlayerAndWhereTheyAre) {
  Player player("Knight", 40, 1);
  player.TakeDamage(5);
  player.AddShield(3);
  player.GainGold(17);

  ftxui::Screen screen = Draw(RenderStatusBar(player, "Shop", "Floor 2"));

  EXPECT_TRUE(FindText(screen, "Knight").has_value());
  EXPECT_TRUE(FindText(screen, "HP 35/40").has_value());
  EXPECT_TRUE(FindText(screen, "Shield 3").has_value());
  EXPECT_TRUE(FindText(screen, "Gold 17").has_value());
  EXPECT_TRUE(FindText(screen, "Shop").has_value());
  EXPECT_TRUE(FindText(screen, "Floor 2").has_value());
}

TEST(RenderCardTest, ShowsNumberCostNameAndDescription) {
  Card card("Strike", "Deal 6 damage.", CardRarity::kCommon, CardType::kAttack,
            1, 6);

  ftxui::Screen screen = Draw(RenderCard(card, 3, false));

  EXPECT_NE(PlainText(screen).find(" 3 \u25CF "), std::string::npos);
  EXPECT_TRUE(FindText(screen, "Strike").has_value());
  EXPECT_TRUE(FindText(screen, "Deal").has_value());
}

TEST(RenderCardTest, ShowsOneDotPerApOfCost) {
  Card card("Dragon Bane", "Deal 22 damage.", CardRarity::kVeryRare,
            CardType::kAttack, 3, 22);

  ftxui::Screen screen = Draw(RenderCard(card, 1, false));

  const std::string three_dots = " 1 \u25CF\u25CF\u25CF ";
  EXPECT_NE(PlainText(screen).find(three_dots), std::string::npos);
  EXPECT_FALSE(FindText(screen, "AP").has_value());
}

TEST(RenderCardTest, FreeCardShowsOneHollowDot) {
  Card card("Quick Stab", "Deal 3 damage.", CardRarity::kCommon,
            CardType::kAttack, 0, 3);

  ftxui::Screen screen = Draw(RenderCard(card, 2, false));

  EXPECT_NE(PlainText(screen).find(" 2 \u25CB "), std::string::npos);
  EXPECT_EQ(PlainText(screen).find("\u25CF"), std::string::npos);
}

TEST(RenderCardTest, ShowsTheRarity) {
  const std::vector<std::pair<CardRarity, std::string>> rarities = {
      {CardRarity::kCommon, "Common"},
      {CardRarity::kRare, "Rare"},
      {CardRarity::kVeryRare, "Very Rare"},
      {CardRarity::kEpic, "Epic"},
  };
  for (const auto& [rarity, name] : rarities) {
    Card card("Strike", "Deal 6 damage.", rarity, CardType::kAttack, 1, 6);

    ftxui::Screen screen = Draw(RenderCard(card, 1, false));

    EXPECT_TRUE(FindText(screen, name).has_value()) << name;
  }
}

TEST(RenderCardTest, LongDescriptionKeepsItsLastLineAndRarity) {
  Card card("Dragon's Fury",
            "Deal 15 damage to all enemies, then gain 10 shield.",
            CardRarity::kEpic, CardType::kAttack, 3, 15);

  const ftxui::Screen screen = Draw(RenderCard(card, 1, false));
  const auto tail = FindText(screen, "shield.");
  const auto rarity = FindText(screen, "Epic");
  ASSERT_TRUE(tail.has_value());
  ASSERT_TRUE(rarity.has_value());
  EXPECT_LT(tail->y, rarity->y);
}

TEST(RenderCardTest, TallDescriptionCannotDisplaceRarity) {
  Card card("Guard", "First line\nSecond line\nThird line\nFourth line\n"
                     "Fifth line\nSixth line\nSeventh line\nEighth line\n"
                     "Ninth line\nTenth line",
            CardRarity::kVeryRare, CardType::kDefense, 2, 12);

  const ftxui::Screen screen = Draw(RenderCard(card, 1, false));
  const auto rarity = FindText(screen, "Very Rare");
  ASSERT_TRUE(rarity.has_value());
  EXPECT_EQ(screen.CellAt(0, rarity->y + 1).character, "\u2570");
  EXPECT_FALSE(FindText(screen, "Tenth line").has_value());
}

TEST(RenderCardTest, BorderTakesTheRarityColor) {
  Card common("Strike", "Deal 6 damage.", CardRarity::kCommon,
              CardType::kAttack, 1, 6);
  Card epic("Strike", "Deal 6 damage.", CardRarity::kEpic, CardType::kAttack, 1,
            6);

  ftxui::Screen common_screen = Draw(RenderCard(common, 1, false));
  ftxui::Screen epic_screen = Draw(RenderCard(epic, 1, false));

  EXPECT_NE(common_screen.CellAt(0, 0).foreground_color,
            epic_screen.CellAt(0, 0).foreground_color);
  EXPECT_EQ(epic_screen.CellAt(0, 0).foreground_color,
            ftxui::Color(ftxui::Color::Gold1));
}

TEST(RenderCardTest, DescriptionKeepsTheDefaultColor) {
  Card card("Strike", "Deal 6 damage.", CardRarity::kEpic, CardType::kAttack, 1,
            6);

  ftxui::Screen screen = Draw(RenderCard(card, 1, false));

  std::optional<CellPosition> deal = FindText(screen, "Deal");
  ASSERT_TRUE(deal.has_value());
  EXPECT_EQ(screen.CellAt(deal->x, deal->y).foreground_color,
            ftxui::Color(ftxui::Color::Default));
}

TEST(RenderCardTest, CostDotsStayOrangeOnAColoredBorder) {
  Card card("Strike", "Deal 6 damage.", CardRarity::kEpic, CardType::kAttack, 1,
            6);

  ftxui::Screen screen = Draw(RenderCard(card, 1, false));

  // The title " 1 \u25CF " starts one cell in, so the dot is at x = 4.
  ASSERT_EQ(screen.CellAt(4, 0).character, "\u25CF");
  EXPECT_EQ(screen.CellAt(4, 0).foreground_color,
            ftxui::Color(ftxui::Color::Orange1));
}

TEST(RenderCardTest, ApColorIsConfinedToTheCostDots) {
  Card card("Strike", "Deal damage.", CardRarity::kRare, CardType::kAttack,
            3, 5);

  for (bool selected : {false, true}) {
    const ftxui::Screen screen = Draw(RenderCard(card, 1, selected));
    const auto orange = ftxui::Color(ftxui::Color::Orange1);
    int dots = 0;
    int spill = 0;
    for (int y = 0; y < screen.dimy(); ++y) {
      for (int x = 0; x < screen.dimx(); ++x) {
        const auto& cell = screen.CellAt(x, y);
        if (y == 0 && cell.character == "\u25CF") {
          EXPECT_EQ(cell.foreground_color, orange);
          ++dots;
        } else if (cell.foreground_color == orange) {
          ++spill;
        }
      }
    }
    EXPECT_EQ(dots, 3);
    EXPECT_EQ(spill, 0) << "selected=" << selected;
  }
}

TEST(RenderApDotsTest, FillsCurrentAndLeavesTheRestHollow) {
  ftxui::Screen screen = Draw(RenderApDots(2, 4));

  const std::string dots = "\u25CF\u25CF\u25CB\u25CB";
  EXPECT_NE(PlainText(screen).find(dots), std::string::npos);
}

TEST(RenderApDotsTest, ShowsEveryPointAboveTheTotal) {
  ftxui::Screen screen = Draw(RenderApDots(3, 0));

  EXPECT_NE(PlainText(screen).find("\u25CF\u25CF\u25CF"), std::string::npos);
  EXPECT_EQ(PlainText(screen).find("\u25CB"), std::string::npos);
}

TEST(RenderCardTest, SelectedCardIsYellow) {
  Card card("Strike", "Deal 6 damage.", CardRarity::kCommon, CardType::kAttack,
            1, 6);

  ftxui::Screen plain = Draw(RenderCard(card, 1, false));
  ftxui::Screen selected = Draw(RenderCard(card, 1, true));

  EXPECT_NE(plain.CellAt(0, 0).foreground_color,
            ftxui::Color(ftxui::Color::Yellow));
  EXPECT_EQ(selected.CellAt(0, 0).foreground_color,
            ftxui::Color(ftxui::Color::Yellow));
}

TEST(ActionButtonTest, EnterRunsTheAction) {
  int clicks = 0;
  ftxui::Component button = ActionButton("Go", [&clicks] { ++clicks; });

  EXPECT_TRUE(Shows(button, "Go"));
  Press(button, ftxui::Event::Return);
  EXPECT_EQ(clicks, 1);
}

TEST(ActionButtonTest, EmptyActionDoesNothing) {
  ftxui::Component button = ActionButton("Go", {});
  EXPECT_NO_THROW(Press(button, ftxui::Event::Return));
}

TEST(DrawnButtonTest, DrawsWithFocusAndRunsTheAction) {
  int clicks = 0;
  ftxui::Component button = DrawnButton(
      [](bool focused) { return ftxui::text(focused ? "focused" : "plain"); },
      [&clicks] { ++clicks; });

  EXPECT_TRUE(Shows(button, "focused"));
  ASSERT_TRUE(Click(button, "focused"));
  EXPECT_EQ(clicks, 1);
}
