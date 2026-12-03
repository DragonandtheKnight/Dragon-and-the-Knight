#include <memory>
#include <type_traits>
#include <vector>

#include "card/block_effect.h"
#include "card/card.h"
#include "card/card_factory.h"
#include "card/card_rarity.h"
#include "card/deck.h"
#include "card/effect_context.h"
#include "card/target_type.h"
#include "enemy/goblin.h"
#include "gtest/gtest.h"
#include "player/player.h"

namespace {

static_assert(std::is_same_v<decltype(CardFactory::CreateInitialDeck()),
                             std::vector<Card>>);

void ExpectStarterComposition(const std::vector<Card>& cards) {
  ASSERT_EQ(cards.size(), 8u);
  int strikes = 0;
  int defends = 0;
  for (const Card& card : cards) {
    EXPECT_EQ(card.GetRarity(), CardRarity::kCommon);
    if (card.GetName() == "Strike") {
      ++strikes;
    } else if (card.GetName() == "Defend") {
      ++defends;
    } else {
      ADD_FAILURE() << "Unexpected starter card: " << card.GetName();
    }
  }
  EXPECT_EQ(strikes, 4);
  EXPECT_EQ(defends, 4);
}

void ExpectStarterMetadata(const Card& card, const Card& definition) {
  EXPECT_EQ(card.GetName(), definition.GetName());
  EXPECT_EQ(card.GetDescription(), definition.GetDescription());
  EXPECT_EQ(card.GetRarity(), definition.GetRarity());
  EXPECT_EQ(card.GetType(), definition.GetType());
  EXPECT_EQ(card.GetCost(), definition.GetCost());
  EXPECT_EQ(card.GetValue(), definition.GetValue());
  EXPECT_EQ(card.GetEffectTargetTypes(), definition.GetEffectTargetTypes());
}

void ExpectStarterEffect(const Card& card) {
  SCOPED_TRACE(card.GetName());
  Player player("Knight", 30, 42);
  Goblin enemy(1, 43);
  EffectContext context;
  context.caster_player = &player;
  context.target_enemy = &enemy;

  card.ApplyEffect(context);

  if (card.GetName() == "Strike") {
    EXPECT_EQ(enemy.GetHp(), 22);
    EXPECT_EQ(player.GetShield(), 0);
  } else {
    ASSERT_EQ(card.GetName(), "Defend");
    EXPECT_EQ(player.GetShield(), 10);
    EXPECT_EQ(enemy.GetHp(), 30);
  }
}

}  // namespace

TEST(InitialDeckTest, ContainsFourStrikesAndFourDefends) {
  ExpectStarterComposition(CardFactory::CreateInitialDeck());
}

TEST(InitialDeckTest, AllCardsMatchTheirFactoryMetadata) {
  const Card strike = CardFactory::CreateStrike();
  const Card defend = CardFactory::CreateDefend();
  for (const Card& card : CardFactory::CreateInitialDeck()) {
    SCOPED_TRACE(card.GetName());
    if (card.GetName() == "Strike") {
      ExpectStarterMetadata(card, strike);
    } else {
      ExpectStarterMetadata(card, defend);
    }
  }
}

TEST(InitialDeckTest, EveryStarterRetainsItsEffect) {
  for (const Card& card : CardFactory::CreateInitialDeck()) {
    ExpectStarterEffect(card);
  }
}

TEST(InitialDeckTest, ExistingDeckCanAddAndDrawAllEightCards) {
  Deck deck(42);
  for (const Card& card : CardFactory::CreateInitialDeck()) {
    deck.AddCard(card);
  }
  ExpectStarterComposition(deck.GetCards());

  deck.StartBattle();
  deck.Draw(8);

  ExpectStarterComposition(deck.GetHand());
  for (const Card& card : deck.GetHand()) {
    ExpectStarterEffect(card);
  }
}

TEST(InitialDeckTest, EditingOneCardLeavesOtherCopiesAndFactoryCallsIntact) {
  auto first = CardFactory::CreateInitialDeck();
  const auto second = CardFactory::CreateInitialDeck();
  ASSERT_EQ(first.size(), 8u);
  first.front().AddEffect(std::make_unique<BlockEffect>(2, TargetType::kSelf));
  ASSERT_EQ(first.front().GetEffectTargetTypes().size(), 2u);

  for (auto card = first.begin() + 1; card != first.end(); ++card) {
    ExpectStarterEffect(*card);
  }
  first.clear();

  ExpectStarterComposition(second);
  for (const Card& card : second) {
    ExpectStarterEffect(card);
  }
  ExpectStarterComposition(CardFactory::CreateInitialDeck());
}

TEST(InitialDeckTest, DrawingAndEditingOneDeckLeavesItsCopyIndependent) {
  Deck first(42);
  for (const Card& card : CardFactory::CreateInitialDeck()) {
    first.AddCard(card);
  }
  Deck second = first;

  first.StartBattle();
  first.Draw(1);
  ASSERT_EQ(first.GetHand().size(), 1u);
  ASSERT_TRUE(first.RemoveCard(0));

  EXPECT_EQ(first.GetCards().size(), 7u);
  EXPECT_TRUE(second.GetHand().empty());
  ExpectStarterComposition(second.GetCards());
  second.StartBattle();
  second.Draw(8);
  ExpectStarterComposition(second.GetHand());
  EXPECT_EQ(first.GetHand().size(), 1u);
  EXPECT_EQ(first.GetCards().size(), 7u);
}
