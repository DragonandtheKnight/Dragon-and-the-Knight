#include "ui/battle_screen.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "card/card.h"
#include "card/card_factory.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "card/damage_effect.h"
#include "card/deck.h"
#include "card/target_type.h"
#include "combat/combat.h"
#include "combat/combat_log.h"
#include "enemy/empty_enemy.h"
#include "enemy/enemy.h"
#include "enemy/enemy_skill.h"
#include "enemy/goblin.h"
#include "enemy/slime.h"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/screen/color.hpp"
#include "ftxui/screen/screen.hpp"
#include "gtest/gtest.h"
#include "player/player.h"
#include "ui/screen_text.h"
#include "ui/test_cards.h"

namespace {

struct Play {
  int card;
  int target;
};

// The shared display-only deck has no effects. Give its attack cards the
// single-enemy effect that the targeting tests are meant to exercise.
void AddBattleTestDeck(Player& player) {
  for (Card& card : TestDeck()) {
    if (card.GetType() == CardType::kAttack) {
      card.AddEffect(std::make_unique<DamageEffect>(card.GetValue(),
                                                    TargetType::kSingleEnemy));
    }
    player.GetDeck().AddCard(card);
  }
}

class BattleScreenTest : public testing::Test {
 protected:
  BattleScreenTest()
      : player_("Knight", 50, 3),
        goblin_(1, 1),
        slime_(1, 2),
        empty_a_(1, 0),
        empty_b_(1, 0),
        combat_(player_, {&goblin_, &slime_, &empty_a_, &empty_b_}) {
    AddBattleTestDeck(player_);
    combat_.StartBattle();
    BattleScreenActions actions;
    actions.on_play_card = [this](int card, int target) {
      plays_.push_back({card, target});
    };
    actions.on_end_turn = [this] { ++end_turns_; };
    actions.on_open_deck = [this] { ++deck_opens_; };
    screen_ = MakeBattleScreen(player_, combat_, 2, std::move(actions));
  }

  // The hand index of the first card named name, or -1.
  int HandIndexOf(const std::string& name) const {
    const std::vector<Card>& hand = player_.GetDeck().GetHand();
    for (int i = 0; i < static_cast<int>(hand.size()); ++i) {
      if (hand[i].GetName() == name) {
        return i;
      }
    }
    return -1;
  }

  Player player_;
  Goblin goblin_;
  Slime slime_;
  EmptyEnemy empty_a_;
  EmptyEnemy empty_b_;
  Combat combat_;
  std::vector<Play> plays_;
  int end_turns_ = 0;
  int deck_opens_ = 0;
  ftxui::Component screen_;
};

using BattleScreenCombatLogTest = BattleScreenTest;

}  // namespace

TEST_F(BattleScreenTest, ShowsTheKnightTheEnemiesAndTheAp) {
  EXPECT_TRUE(Shows(screen_, "Battle"));
  EXPECT_TRUE(Shows(screen_, "Floor 2"));
  EXPECT_TRUE(Shows(screen_, "Goblin"));
  EXPECT_TRUE(Shows(screen_, "Slime"));
  EXPECT_TRUE(Shows(screen_, "HP 50/50"));
  EXPECT_TRUE(Shows(screen_, "3/10"));
  EXPECT_TRUE(Shows(screen_, "+3"));
  EXPECT_TRUE(Shows(screen_, "End Turn"));
}

TEST_F(BattleScreenTest, NextTurnPreviewMatchesUncappedCarryover) {
  combat_.AddNextAp(2);

  EXPECT_TRUE(Shows(screen_, "Unused AP carries over (max 10)"));
  EXPECT_TRUE(Shows(screen_, "Next turn: 3 + 5 = 8 AP"));
  EXPECT_FALSE(Shows(screen_, "capped at"));
  combat_.EndRound();
  EXPECT_EQ(combat_.GetCurrentAp(), 8);
}

TEST_F(BattleScreenTest, NextTurnPreviewMatchesCappedCarryover) {
  combat_.EndRound();
  combat_.EndRound();
  ASSERT_EQ(combat_.GetCurrentAp(), 9);

  EXPECT_TRUE(Shows(screen_, "Next turn: 9 + 3 = 10 AP (capped at 10)"));
  combat_.EndRound();
  EXPECT_EQ(combat_.GetCurrentAp(), 10);
}

TEST_F(BattleScreenTest, NextTurnPreviewUsesTheUpgradedMaxEnergy) {
  EXPECT_TRUE(Shows(screen_, "Unused AP carries over (max 10)"));
  player_.IncreaseMaxEnergy(1);
  combat_.AddNextAp(6);

  EXPECT_TRUE(Shows(screen_, "Unused AP carries over (max 11)"));
  EXPECT_FALSE(Shows(screen_, "Unused AP carries over (max 10)"));
  EXPECT_TRUE(Shows(screen_, "Next turn: 3 + 9 = 11 AP (capped at 11)"));
  combat_.EndRound();
  EXPECT_EQ(combat_.GetCurrentAp(), 11);
}

TEST_F(BattleScreenTest, HighApStillLeavesRoomForThePreviewAndButtons) {
  player_.IncreaseMaxEnergy(5);
  combat_.AddNextAp(10);
  combat_.EndRound();
  ASSERT_EQ(combat_.GetCurrentAp(), 15);
  combat_.AddNextAp(12);

  EXPECT_TRUE(Shows(screen_, "15/15"));
  EXPECT_TRUE(Shows(screen_, "+15"));
  EXPECT_TRUE(Shows(screen_, "Next turn: 15 + 15 = 15 AP (capped at 15)"));
  EXPECT_TRUE(Shows(screen_, "End Turn"));
  EXPECT_TRUE(Shows(screen_, "Deck"));
  EXPECT_TRUE(Shows(screen_, "Combat Log"));
}

// Intent names wrap, so this looks for a single word of "Goblin hit".
TEST_F(BattleScreenTest, ShowsTheIntentOfEachEnemy) {
  EXPECT_TRUE(Shows(screen_, "hit"));
}

// A level 1 goblin always hits for 5, so its card text is known.
TEST_F(BattleScreenTest, ShowsWhatTheIntentDoes) {
  EXPECT_TRUE(Shows(screen_, "Deals"));
  EXPECT_TRUE(Shows(screen_, "damage"));
}

TEST_F(BattleScreenTest, ShowsEveryCardInHand) {
  for (const Card& card : player_.GetDeck().GetHand()) {
    EXPECT_TRUE(Shows(screen_, card.GetName())) << card.GetName();
  }
}

TEST_F(BattleScreenTest, EmptySlotsAreNotDrawn) {
  EXPECT_FALSE(Shows(screen_, "HP 0/0"));
  EXPECT_FALSE(Shows(screen_, "Defeated"));
}

TEST_F(BattleScreenTest, CardWithoutTargetIsPlayedAtOnce) {
  const int guard = HandIndexOf("Guard");
  if (guard < 0) {
    GTEST_SKIP() << "No Guard in this hand";
  }

  ASSERT_TRUE(Click(screen_, "Guard"));

  ASSERT_EQ(plays_.size(), 1u);
  EXPECT_EQ(plays_[0].card, guard);
  EXPECT_EQ(plays_[0].target, -1);
}

TEST_F(BattleScreenTest, AttackWaitsForATarget) {
  const int strike = HandIndexOf("Strike");
  ASSERT_GE(strike, 0);

  ASSERT_TRUE(Click(screen_, "Strike"));
  EXPECT_TRUE(plays_.empty());
  EXPECT_TRUE(Shows(screen_, "Choose a target"));

  ASSERT_TRUE(Click(screen_, "Slime"));
  ASSERT_EQ(plays_.size(), 1u);
  EXPECT_EQ(plays_[0].card, strike);
  EXPECT_EQ(plays_[0].target, 1);
}

TEST_F(BattleScreenTest, EnterTargetsTheFirstLivingEnemy) {
  goblin_.TakeDamage(1000);
  ASSERT_TRUE(Click(screen_, "Strike"));

  Press(screen_, ftxui::Event::Return);

  ASSERT_EQ(plays_.size(), 1u);
  EXPECT_EQ(plays_[0].target, 1);
}

TEST_F(BattleScreenTest, EscapeCancelsTheTarget) {
  ASSERT_TRUE(Click(screen_, "Strike"));
  Press(screen_, ftxui::Event::Escape);

  EXPECT_FALSE(Shows(screen_, "Choose a target"));
  ASSERT_TRUE(Click(screen_, "Goblin"));
  EXPECT_TRUE(plays_.empty());
}

TEST_F(BattleScreenTest, EnemiesCannotBeClickedWithoutACard) {
  ASSERT_TRUE(Click(screen_, "Goblin"));
  EXPECT_TRUE(plays_.empty());
}

TEST_F(BattleScreenTest, DefeatedEnemyIsShownAndCannotBeTargeted) {
  goblin_.TakeDamage(1000);
  EXPECT_TRUE(Shows(screen_, "Defeated"));

  ASSERT_TRUE(Click(screen_, "Strike"));
  ASSERT_TRUE(Click(screen_, "Goblin"));
  EXPECT_TRUE(plays_.empty());
}

TEST_F(BattleScreenTest, KeysEndTheTurnAndOpenTheDeck) {
  Press(screen_, ftxui::Event::Character('e'));
  Press(screen_, ftxui::Event::Character('b'));

  EXPECT_EQ(end_turns_, 1);
  EXPECT_EQ(deck_opens_, 1);
}

TEST_F(BattleScreenTest, ButtonsEndTheTurnAndOpenTheDeck) {
  ASSERT_TRUE(Click(screen_, "End Turn"));
  ASSERT_TRUE(Click(screen_, "Deck"));

  EXPECT_EQ(end_turns_, 1);
  EXPECT_EQ(deck_opens_, 1);
}

TEST_F(BattleScreenTest, RedrawShowsTheChangedBattle) {
  goblin_.TakeDamage(3);
  player_.AddShield(4);

  EXPECT_TRUE(Shows(screen_, "Shield 4"));
  EXPECT_TRUE(Shows(screen_, "HP " + std::to_string(goblin_.GetHp())));
}

TEST_F(BattleScreenTest, ApIsFilledCirclesThenHollowUpToTheMaximum) {
  ftxui::Screen screen = Draw(screen_);
  std::optional<CellPosition> label = FindText(screen, "AP   ");
  ASSERT_TRUE(label.has_value());

  const int first = label->x + 5;
  for (int i = 0; i < player_.GetMaxEnergy(); ++i) {
    const ftxui::Cell& cell = screen.CellAt(first + i, label->y);
    EXPECT_EQ(cell.character, i < 3 ? "\u25CF" : "\u25CB") << i;
  }
  EXPECT_EQ(screen.CellAt(first, label->y).foreground_color,
            ftxui::Color(ftxui::Color::Orange1));
}

TEST_F(BattleScreenTest, NextTurnApIsFilledCircles) {
  ftxui::Screen screen = Draw(screen_);
  std::optional<CellPosition> label = FindText(screen, "Next ");
  ASSERT_TRUE(label.has_value());

  for (int i = 0; i < 3; ++i) {
    EXPECT_EQ(screen.CellAt(label->x + 5 + i, label->y).character, "\u25CF");
  }
  EXPECT_TRUE(FindText(screen, " +3").has_value());
}

TEST_F(BattleScreenTest, SpendingApEmptiesCircles) {
  ASSERT_TRUE(combat_.UseCard(0, 0) || combat_.UseCard(0, -1));
  ftxui::Screen screen = Draw(screen_);
  std::optional<CellPosition> label = FindText(screen, "AP   ");
  ASSERT_TRUE(label.has_value());

  EXPECT_EQ(screen.CellAt(label->x + 6, label->y).character, "\u25CF");
  EXPECT_EQ(screen.CellAt(label->x + 7, label->y).character, "\u25CB");
  EXPECT_TRUE(FindText(screen, "2/10").has_value());
}

TEST_F(BattleScreenTest, PileCountsUpdateAfterPlayingAndReshuffling) {
  EXPECT_TRUE(Shows(screen_, "Draw 3  Discard 0"));

  const int strike = HandIndexOf("Strike");
  ASSERT_GE(strike, 0);
  ASSERT_TRUE(combat_.UseCard(strike, 0));
  EXPECT_TRUE(Shows(screen_, "Draw 3  Discard 1"));

  // Ending the turn discards the remaining hand, then recycles the discard
  // pile when the three cards left in the draw pile run out.
  combat_.EndRound();
  EXPECT_TRUE(Shows(screen_, "Draw 3  Discard 0"));
}

TEST_F(BattleScreenTest, EmptyHandTellsThePlayerToEndTheTurn) {
  player_.GetDeck().DiscardHand();
  EXPECT_TRUE(Shows(screen_, "No cards left"));
}

TEST(BattleScreenNoActionsTest, MissingCallbacksDoNothing) {
  Player player("Knight", 50, 3);
  AddBattleTestDeck(player);
  Goblin goblin(1, 1);
  EmptyEnemy a(1, 0);
  EmptyEnemy b(1, 0);
  EmptyEnemy c(1, 0);
  Combat combat(player, {&goblin, &a, &b, &c});
  combat.StartBattle();
  ftxui::Component screen = MakeBattleScreen(player, combat, 1, {});

  EXPECT_NO_THROW(Press(screen, ftxui::Event::Return));
  EXPECT_NO_THROW(Press(screen, ftxui::Event::Return));
  EXPECT_NO_THROW(Press(screen, ftxui::Event::Character('e')));
  EXPECT_NO_THROW(Press(screen, ftxui::Event::Character('b')));
}

TEST_F(BattleScreenTest, EnemyShieldIsShownOnItsFrame) {
  goblin_.AddShield(7);

  EXPECT_TRUE(Shows(screen_, " 1 Shield 7 "));
}

TEST_F(BattleScreenTest, KeyHintsFitOnTheScreen) {
  EXPECT_TRUE(Shows(screen_, "e end turn"));
}

TEST_F(BattleScreenTest, TargetPromptReplacesTheKeyHints) {
  ASSERT_GE(HandIndexOf("Strike"), 0);
  ASSERT_TRUE(Click(screen_, "Strike"));

  EXPECT_TRUE(Shows(screen_, "Choose a target"));
  EXPECT_FALSE(Shows(screen_, "e end turn"));
}

TEST(BattleScreenLayoutTest, DashPreviewMatchesTheNextRoundsDamage) {
  for (const int enrage_round : {12, 2}) {
    const int damage = enrage_round == 12 ? 18 : 20;
    bool found_dash = false;
    for (uint32_t seed = 1; seed < 200; ++seed) {
      Player player("Knight", 80, 3);
      Goblin goblin(3, seed);
      EmptyEnemy a(3, 0), b(3, 0), c(3, 0);
      Combat combat(player, {&goblin, &a, &b, &c});
      combat.SetRules({140, 85, enrage_round, 10});
      combat.StartBattle();
      if (combat.GetNextAct(0) != EnemySkill::kGoblinDashLv3) {
        continue;
      }
      const auto screen = MakeBattleScreen(player, combat, 3, {});
      const std::string preview = PlainText(Draw(screen));
      EXPECT_NE(preview.find(std::to_string(damage) + "dmg"),
                std::string::npos) << preview;
      combat.EndRound();
      ASSERT_EQ(combat.GetNextAct(0), EnemySkill::kGoblinDashAttackLv3);
      ASSERT_EQ(player.GetHp(), 80);
      combat.EndRound();
      EXPECT_EQ(player.GetHp(), 80 - damage);
      found_dash = true;
      break;
    }
    EXPECT_TRUE(found_dash);
  }
}

TEST(BattleScreenLayoutTest, LifeDrainShowsHealingForTheCurrentDifficulty) {
  for (const int percent : {100, 85, 70}) {
    Player player("Knight", 80, 3);
    player.TakeDamage(20);
    player.GetDeck().AddCard(CardFactory::CreateLifeDrain());
    Goblin goblin(1, 1);
    EmptyEnemy a(1, 0), b(1, 0), c(1, 0);
    Combat combat(player, {&goblin, &a, &b, &c});
    combat.SetRules({140, percent});
    combat.StartBattle();
    const int healing = percent == 100 ? 10 : percent == 85 ? 9 : 7;
    const auto screen = MakeBattleScreen(player, combat, 1, {});
    const std::string rendered = PlainText(Draw(screen));
    EXPECT_NE(rendered.find("Heal" + std::to_string(healing) + "HP"),
              std::string::npos) << rendered;
    ASSERT_TRUE(combat.UseCard(0, 0));
    EXPECT_EQ(player.GetHp(), 60 + healing);
  }
}

TEST(BattleScreenLayoutTest, FourGoblinCaptainsShowTheirFullNames) {
  Player player("Knight", 50, 3);
  AddBattleTestDeck(player);
  Goblin a(2, 1), b(2, 1), c(2, 1), d(2, 1);
  Combat combat(player, {&a, &b, &c, &d});
  combat.StartBattle();
  const auto screen = MakeBattleScreen(player, combat, 2, {});
  const std::string text = PlainText(Draw(screen));
  SCOPED_TRACE(text);

  int complete_names = 0;
  for (std::size_t pos = text.find("Captain"); pos != std::string::npos;
       pos = text.find("Captain", pos + 1)) {
    ++complete_names;
  }
  EXPECT_EQ(complete_names, 4);
  EXPECT_TRUE(Shows(screen, "e end turn"));
  EXPECT_TRUE(Shows(screen, "Combat Log"));
}

// A level 3 goblin's dash has the longest intent text. Four of them must fit
// with the hand and the key hints on one screen.
TEST(BattleScreenLayoutTest, LongestIntentFitsWithEverythingElse) {
  for (uint32_t seed = 1; seed < 200; ++seed) {
    Player player("Knight", 50, 3);
    AddBattleTestDeck(player);
    Goblin a(3, seed);
    Goblin b(3, seed);
    Goblin c(3, seed);
    Goblin d(3, seed);
    Combat combat(player, {&a, &b, &c, &d});
    combat.StartBattle();
    if (combat.GetNextAct(0) != EnemySkill::kGoblinDashLv3) {
      continue;
    }
    player.IncreaseMaxEnergy(1);
    combat.AddNextAp(7);
    int target = -1;
    int end_turns = 0;
    BattleScreenActions actions;
    actions.on_play_card = [&target](int, int slot) { target = slot; };
    actions.on_end_turn = [&end_turns] { ++end_turns; };
    const auto screen = MakeBattleScreen(player, combat, 3, std::move(actions));

    EXPECT_TRUE(Shows(screen, "dmg"));
    EXPECT_TRUE(Shows(screen, "Draw 3  Discard 0"));
    EXPECT_TRUE(Shows(screen, "Unused AP carries over (max 11)"));
    EXPECT_TRUE(Shows(screen, "Next turn: 3 + 10 = 11 AP (capped at 11)"));
    EXPECT_TRUE(Shows(screen, "e end turn"));
    EXPECT_TRUE(Shows(screen, "Common"));
    EXPECT_TRUE(Shows(screen, "Combat Log"));
    EXPECT_TRUE(Shows(screen, "Round 1"));
    const std::string text = PlainText(Draw(screen));
    const auto occurrences = [&text](const std::string& label) {
      int count = 0;
      for (std::size_t offset = text.find(label); offset != std::string::npos;
           offset = text.find(label, offset + label.size())) {
        ++count;
      }
      return count;
    };
    EXPECT_EQ(occurrences("dmg"), 4);
    EXPECT_EQ(occurrences("Common"), 5);
    ASSERT_TRUE(Click(screen, "Strike"));
    Press(screen, ftxui::Event::ArrowRight);
    Press(screen, ftxui::Event::Return);
    EXPECT_EQ(target, 1);
    Press(screen, ftxui::Event::Character('e'));
    EXPECT_EQ(end_turns, 1);
    return;
  }
  FAIL() << "No seed gave a level 3 goblin a dash";
}

// Halo only ever acts on the player, so it must not ask for an enemy even
// though it is a special card.
TEST(BattleScreenSelfOnlyTest, SelfOnlySpecialCardIsPlayedAtOnce) {
  Player player("Knight", 50, 3);
  for (int i = 0; i < 5; ++i) {
    player.GetDeck().AddCard(CardFactory::CreateHalo());
  }
  Goblin goblin(1, 1);
  EmptyEnemy a(1, 0);
  EmptyEnemy b(1, 0);
  EmptyEnemy c(1, 0);
  Combat combat(player, {&goblin, &a, &b, &c});
  combat.StartBattle();
  std::vector<Play> plays;
  BattleScreenActions actions;
  actions.on_play_card = [&plays](int card, int target) {
    plays.push_back({card, target});
  };
  actions.on_end_turn = [] {};
  actions.on_open_deck = [] {};
  ftxui::Component screen =
      MakeBattleScreen(player, combat, 1, std::move(actions));

  ASSERT_TRUE(Click(screen, "Halo"));
  ASSERT_EQ(plays.size(), 1u);
  EXPECT_EQ(plays[0].target, -1);
}

TEST(BattleScreenTargetingTest, AllEnemyCardsPlayImmediately) {
  const struct {
    Card card;
    bool click;
  } cases[] = {
      {CardFactory::CreateWhirlwind(), true},
      {CardFactory::CreateWhirlwind(), false},
      {CardFactory::CreateCleave(), false},
      {CardFactory::CreateContinuedDamage(), false},
      {CardFactory::CreateDragonsFury(), false},
  };
  for (const auto& [card, click] : cases) {
    SCOPED_TRACE(card.GetName() + (click ? " by mouse" : " by keyboard"));
    Player player("Knight", 50, 3);
    player.GetDeck().AddCard(card);
    Goblin goblin(2, 1);
    EmptyEnemy empty(2, 0);
    Combat combat(player, {&goblin, &empty, &empty, &empty});
    combat.StartBattle();
    combat.EndRound();
    ASSERT_GE(combat.GetCurrentAp(), card.GetCost());

    int plays = 0;
    BattleScreenActions actions;
    actions.on_play_card = [&](int index, int target) {
      ++plays;
      EXPECT_EQ(index, 0);
      EXPECT_EQ(target, -1);
      EXPECT_TRUE(combat.UseCard(index, target));
    };
    const auto screen = MakeBattleScreen(player, combat, 2, std::move(actions));

    ASSERT_EQ(player.GetDeck().GetHand().size(), 1u);
    if (click) {
      ASSERT_TRUE(Click(screen, card.GetName()));
    } else {
      Press(screen, ftxui::Event::Return);
    }

    EXPECT_EQ(plays, 1);
    EXPECT_FALSE(Shows(screen, "Choose a target"));
    EXPECT_TRUE(player.GetDeck().GetHand().empty());
  }
}

TEST(BattleScreenTargetingTest, ClickingCleaveResolvesLivingEnemiesOnce) {
  using EventType = CombatLogEventType;
  using Source = CombatLogSource;
  using Target = CombatLogTarget;

  Player player("Knight", 50, 3);
  const Card cleave = CardFactory::CreateCleave();
  auto& deck = player.GetDeck();
  deck.AddCard(cleave);
  Goblin survivor(1, 1), defeated_by_cleave(1, 2), already_defeated(1, 3);
  EmptyEnemy empty(1, 0);
  const int survivor_hp = survivor.GetHp();
  defeated_by_cleave.TakeDamage(defeated_by_cleave.GetHp() - 7);
  already_defeated.TakeDamage(already_defeated.GetHp());
  Combat combat(player,
                {&survivor, &empty, &defeated_by_cleave, &already_defeated});
  combat.StartBattle();
  const int initial_ap = combat.GetCurrentAp();

  int plays = 0;
  BattleScreenActions actions;
  actions.on_play_card = [&](int index, int target) {
    ++plays;
    EXPECT_EQ(target, -1);
    EXPECT_TRUE(combat.UseCard(index, target));
  };
  const auto screen = MakeBattleScreen(player, combat, 1, std::move(actions));

  ASSERT_TRUE(Click(screen, "Cleave"));

  EXPECT_FALSE(Shows(screen, "Choose a target"));
  EXPECT_EQ(plays, 1);
  EXPECT_EQ(survivor.GetHp(), survivor_hp - 10);
  EXPECT_EQ(defeated_by_cleave.GetHp(), 0);
  EXPECT_FALSE(defeated_by_cleave.IsAlive());
  EXPECT_EQ(already_defeated.GetHp(), 0);
  EXPECT_FALSE(already_defeated.IsAlive());
  EXPECT_EQ(empty.GetHp(), 0);
  EXPECT_EQ(combat.GetCurrentAp(), initial_ap - cleave.GetCost());
  EXPECT_TRUE(deck.GetHand().empty());
  EXPECT_EQ(deck.GetDiscardPileSize(), 1u);

  const auto& log = combat.GetLog().GetEntries();
  const std::vector<CombatLogEntry> expected = {
      {EventType::kRoundStarted, "", Target::kNone, std::nullopt, 0,
       Source::kNone, std::nullopt, 1},
      {EventType::kCardPlayed, "Cleave", Target::kNone, std::nullopt, 0,
       Source::kPlayer, std::nullopt, 1},
      {EventType::kDamage, "Cleave", Target::kEnemy, 0, 10, Source::kPlayer,
       std::nullopt, 1},
      {EventType::kDamage, "Cleave", Target::kEnemy, 2, 7, Source::kPlayer,
       std::nullopt, 1},
      {EventType::kEnemyDefeated, "Cleave", Target::kEnemy, 2, 0,
       Source::kPlayer, std::nullopt, 1},
  };
  ASSERT_EQ(log.size(), expected.size());
  for (std::size_t i = 0; i < log.size(); ++i) {
    SCOPED_TRACE(i);
    EXPECT_EQ(log[i].type, expected[i].type);
    EXPECT_EQ(log[i].action_name, expected[i].action_name);
    EXPECT_EQ(log[i].target, expected[i].target);
    EXPECT_EQ(log[i].enemy_slot, expected[i].enemy_slot);
    EXPECT_EQ(log[i].amount, expected[i].amount);
    EXPECT_EQ(log[i].source, expected[i].source);
    EXPECT_EQ(log[i].source_enemy_slot, expected[i].source_enemy_slot);
    EXPECT_EQ(log[i].round_number, expected[i].round_number);
  }
  EXPECT_TRUE(Shows(screen, "Player plays Cleave"));
  EXPECT_TRUE(Shows(screen, "Player -> Goblin #3: defeated"));
}

TEST(BattleScreenTargetingTest, UnaffordableCleaveIgnoresClickAndEnter) {
  Player player("Knight", 50, 3);
  auto& deck = player.GetDeck();
  deck.AddCard(CardFactory::CreateCleave());
  deck.AddCard(CardFactory::CreateLifeDrain());
  Goblin goblin(2, 1);
  EmptyEnemy empty(2, 0);
  Combat combat(player, {&goblin, &empty, &empty, &empty});
  combat.StartBattle();
  ASSERT_EQ(deck.GetHand().size(), 2u);
  const int life_drain = deck.GetHand()[0].GetName() == "Life Drain" ? 0 : 1;
  ASSERT_TRUE(combat.UseCard(life_drain, 0));
  ASSERT_EQ(deck.GetHand().size(), 1u);
  ASSERT_LT(combat.GetCurrentAp(), deck.GetHand().front().GetCost());
  const int ap_before = combat.GetCurrentAp();
  const int hp_before = goblin.GetHp();
  const auto log_size = combat.GetLog().GetEntries().size();

  int plays = 0;
  BattleScreenActions actions;
  actions.on_play_card = [&](int, int) { ++plays; };
  const auto screen = MakeBattleScreen(player, combat, 2, std::move(actions));

  ASSERT_TRUE(Click(screen, "Cleave"));
  Press(screen, ftxui::Event::Return);

  EXPECT_EQ(plays, 0);
  EXPECT_FALSE(Shows(screen, "Choose a target"));
  EXPECT_EQ(combat.GetCurrentAp(), ap_before);
  EXPECT_EQ(goblin.GetHp(), hp_before);
  EXPECT_EQ(combat.GetLog().GetEntries().size(), log_size);
  ASSERT_EQ(deck.GetHand().size(), 1u);
  EXPECT_EQ(deck.GetHand().front().GetName(), "Cleave");
  EXPECT_EQ(deck.GetDiscardPileSize(), 1u);
}

TEST(BattleScreenTargetingTest,
     MixedAreaAndSingleEnemyEffectsStillNeedATarget) {
  Player player("Knight", 50, 3);
  Card card("Sweep and Focus", "", CardRarity::kCommon, CardType::kSpecial, 1,
            0);
  card.AddEffect(std::make_unique<DamageEffect>(3, TargetType::kAllEnemies));
  card.AddEffect(std::make_unique<DamageEffect>(4, TargetType::kSingleEnemy));
  player.GetDeck().AddCard(card);
  Goblin first(1, 1), second(1, 2);
  EmptyEnemy empty(1, 0);
  Combat combat(player, {&first, &second, &empty, &empty});
  combat.StartBattle();
  const int first_hp = first.GetHp();
  const int second_hp = second.GetHp();

  std::vector<Play> plays;
  BattleScreenActions actions;
  actions.on_play_card = [&](int index, int target) {
    plays.push_back({index, target});
    EXPECT_TRUE(combat.UseCard(index, target));
  };
  const auto screen = MakeBattleScreen(player, combat, 1, std::move(actions));

  Press(screen, ftxui::Event::Return);
  ASSERT_TRUE(Shows(screen, "Choose a target"));
  EXPECT_TRUE(plays.empty());

  Press(screen, ftxui::Event::ArrowRight);
  Press(screen, ftxui::Event::Return);

  ASSERT_EQ(plays.size(), 1u);
  EXPECT_EQ(plays.front().target, 1);
  EXPECT_EQ(first.GetHp(), first_hp - 3);
  EXPECT_EQ(second.GetHp(), second_hp - 7);
}

TEST_F(BattleScreenCombatLogTest, ShowsLiveLogBelowTheBattleHints) {
  const auto screen = Draw(screen_);
  const auto log = FindText(screen, "Combat Log");
  const auto hints = FindText(screen, "e end turn");
  ASSERT_TRUE(log && hints);
  EXPECT_GT(log->y, hints->y);
  EXPECT_TRUE(Shows(screen_, "Round 1"));

  const int strike = HandIndexOf("Strike");
  ASSERT_GE(strike, 0);
  ASSERT_TRUE(combat_.UseCard(strike, 0));
  EXPECT_TRUE(Shows(screen_, "Player plays Strike"));
  combat_.EndRound();
  EXPECT_TRUE(Shows(screen_, "Round 2"));
  bool saw_enemy_damage = false;
  for (int page = 0; page < 7; ++page) {
    Press(screen_, ftxui::Event::PageUp);
    saw_enemy_damage =
        saw_enemy_damage || Shows(screen_, "Goblin #1 -> Player: -3 HP");
  }
  EXPECT_TRUE(saw_enemy_damage);
  EXPECT_TRUE(Shows(screen_, "Round 1"));
  EXPECT_FALSE(Shows(screen_, "Round 2"));
  Press(screen_, ftxui::Event::End);
  EXPECT_TRUE(Shows(screen_, "Round 2"));
}

TEST_F(BattleScreenCombatLogTest, PagingTheLogKeepsTargetingAndBattleKeys) {
  const int strike = HandIndexOf("Strike");
  ASSERT_GE(strike, 0);
  ASSERT_TRUE(Click(screen_, "Strike"));
  ASSERT_TRUE(Shows(screen_, "Choose a target"));

  ASSERT_TRUE(Shows(screen_, "Combat Log"));
  Press(screen_, ftxui::Event::PageUp);
  Press(screen_, ftxui::Event::PageDown);
  Press(screen_, ftxui::Event::End);

  ASSERT_TRUE(Shows(screen_, "Choose a target"));
  Press(screen_, ftxui::Event::ArrowRight);
  Press(screen_, ftxui::Event::Return);
  ASSERT_EQ(plays_.size(), 1u);
  EXPECT_EQ(plays_[0].card, strike);
  EXPECT_EQ(plays_[0].target, 1);
  Press(screen_, ftxui::Event::Character('e'));
  Press(screen_, ftxui::Event::Character('b'));
  EXPECT_EQ(end_turns_, 1);
  EXPECT_EQ(deck_opens_, 1);
}
