#include "card/card.h"
#include "card/card_factory.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "card/deck.h"
#include "gtest/gtest.h"

TEST(CardPriceTest, CommonDefaultsToTwentyGold) {
  const Card card("Common", "", CardRarity::kCommon, CardType::kAttack, 1, 5);
  EXPECT_EQ(card.GetPrice(), 20);
}

TEST(CardPriceTest, RareDefaultsToFiftyGold) {
  const Card card("Rare", "", CardRarity::kRare, CardType::kAttack, 1, 5);
  EXPECT_EQ(card.GetPrice(), 50);
}

TEST(CardPriceTest, VeryRareDefaultsToEightyGold) {
  const Card card("Very Rare", "", CardRarity::kVeryRare, CardType::kAttack, 1,
                  5);
  EXPECT_EQ(card.GetPrice(), 80);
}

TEST(CardPriceTest, EpicDefaultsToOneHundredTwentyGold) {
  const Card card("Epic", "", CardRarity::kEpic, CardType::kAttack, 1, 5);
  EXPECT_EQ(card.GetPrice(), 120);
}

TEST(CardPriceTest, ExplicitGoldPriceKeepsTheCardsRarity) {
  const Card card("Override", "", CardRarity::kRare, CardType::kAttack, 2, 5,
                  35);
  EXPECT_EQ(card.GetPrice(), 35);
  EXPECT_EQ(card.GetRarity(), CardRarity::kRare);
}

TEST(CardPriceTest, OverridesDoNotChangeOtherCardsOfTheSameRarity) {
  const Card first("First", "", CardRarity::kRare, CardType::kAttack, 1, 5, 25);
  const Card second("Second", "", CardRarity::kRare, CardType::kAttack, 1, 5,
                    65);
  const Card standard("Standard", "", CardRarity::kRare, CardType::kAttack, 1,
                      5);
  EXPECT_EQ(first.GetPrice(), 25);
  EXPECT_EQ(second.GetPrice(), 65);
  EXPECT_EQ(standard.GetPrice(), 50);
}

TEST(CardPriceTest, ApCostAndGoldPriceAreIndependent) {
  const Card cheap("Cheap", "", CardRarity::kCommon, CardType::kAttack, 3, 5,
                   10);
  const Card pricey("Pricey", "", CardRarity::kCommon, CardType::kAttack, 3, 5,
                    45);
  const Card low_ap("Low AP", "", CardRarity::kCommon, CardType::kAttack, 1, 5,
                    45);
  EXPECT_EQ(cheap.GetCost(), 3);
  EXPECT_EQ(pricey.GetCost(), 3);
  EXPECT_EQ(low_ap.GetCost(), 1);
  EXPECT_EQ(cheap.GetPrice(), 10);
  EXPECT_EQ(pricey.GetPrice(), 45);
  EXPECT_EQ(low_ap.GetPrice(), 45);
}

TEST(CardPriceTest, CopyConstructionPreservesExplicitPrice) {
  const Card original("Override", "", CardRarity::kRare, CardType::kAttack, 2,
                      5, 35);
  const Card copied_card(original);
  EXPECT_EQ(copied_card.GetPrice(), 35);
  EXPECT_EQ(copied_card.GetCost(), 2);
  EXPECT_EQ(copied_card.GetRarity(), CardRarity::kRare);
}

TEST(CardPriceTest, CopyAssignmentReplacesTheDestinationPrice) {
  const Card original("Override", "", CardRarity::kRare, CardType::kAttack, 2,
                      5, 35);
  Card assigned("Standard", "", CardRarity::kCommon, CardType::kAttack, 1, 5);

  assigned = original;

  EXPECT_EQ(assigned.GetPrice(), 35);
  EXPECT_EQ(assigned.GetCost(), 2);
  EXPECT_EQ(assigned.GetRarity(), CardRarity::kRare);
}

TEST(CardPriceTest, DeckPreservesPriceThroughDrawDiscardAndRecycle) {
  const Card card("Override", "", CardRarity::kRare, CardType::kAttack, 2, 5,
                  35);
  Deck deck(42);
  deck.AddCard(card);
  ASSERT_EQ(deck.GetCards().size(), 1u);
  EXPECT_EQ(deck.GetCards().front().GetPrice(), 35);

  deck.StartBattle();
  deck.Draw(1);
  ASSERT_EQ(deck.GetHand().size(), 1u);
  EXPECT_EQ(deck.GetHand().front().GetPrice(), 35);

  ASSERT_TRUE(deck.DiscardPlayedCard(0));
  deck.Draw(1);
  ASSERT_EQ(deck.GetHand().size(), 1u);
  EXPECT_EQ(deck.GetHand().front().GetPrice(), 35);
  EXPECT_EQ(deck.GetHand().front().GetCost(), 2);
}

TEST(CardPriceTest, ExistingFactoryCardsUseTheirRarityPrices) {
  const Card strike = CardFactory::CreateStrike();
  const Card defend = CardFactory::CreateDefend();
  const Card life_drain = CardFactory::CreateLifeDrain();
  const Card whirlwind = CardFactory::CreateWhirlwind();

  EXPECT_EQ(strike.GetCost(), 1);
  EXPECT_EQ(strike.GetPrice(), 20);
  EXPECT_EQ(defend.GetCost(), 1);
  EXPECT_EQ(defend.GetPrice(), 20);
  EXPECT_EQ(life_drain.GetCost(), 2);
  EXPECT_EQ(life_drain.GetPrice(), 50);
  EXPECT_EQ(whirlwind.GetCost(), 1);
  EXPECT_EQ(whirlwind.GetPrice(), 50);
}
