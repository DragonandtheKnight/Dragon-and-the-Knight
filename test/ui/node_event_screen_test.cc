#include "ui/node_event_screen.h"

#include <utility>
#include <vector>

#include "combat/combat.h"
#include "enemy/empty_enemy.h"
#include "enemy/goblin.h"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "game/rng.h"
#include "gtest/gtest.h"
#include "level/entertainment.h"
#include "level/event.h"
#include "level/rest.h"
#include "player/player.h"
#include "ui/screen_text.h"

namespace {

class NodeEventScreenTest : public testing::Test {
 protected:
  NodeEventScreenTest() : player_("Knight", 50, 1), rng_(5) {}

  ftxui::Component Make(const Level& level) {
    NodeEventScreenActions actions;
    actions.on_choose = [this](int index) { chosen_.push_back(index); };
    actions.on_leave = [this] { ++leaves_; };
    return MakeNodeEventScreen(player_, level, 1, std::move(actions));
  }

  Player player_;
  Rng rng_;
  std::vector<int> chosen_;
  int leaves_ = 0;
};

}  // namespace

TEST_F(NodeEventScreenTest, EventShowsItsStoryAndChoices) {
  Event event(4, rng_);
  event.Enter(player_);
  ftxui::Component screen = Make(event);

  EXPECT_TRUE(Shows(screen, "Event"));
  EXPECT_TRUE(Shows(screen, event.GetDescription()));
  EXPECT_TRUE(Shows(screen, "1. " + event.GetChoices()[0]));
  EXPECT_TRUE(Shows(screen, "2. " + event.GetChoices()[1]));
  EXPECT_TRUE(Shows(screen, "Leave"));
}

TEST_F(NodeEventScreenTest, NumberClickAndEnterChoose) {
  Event event(4, rng_);
  event.Enter(player_);
  ftxui::Component screen = Make(event);

  Press(screen, ftxui::Event::Character('2'));
  ASSERT_TRUE(Click(screen, "1. " + event.GetChoices()[0]));
  Press(screen, ftxui::Event::Return);

  EXPECT_EQ(chosen_, (std::vector<int>{1, 0, 0}));
}

TEST_F(NodeEventScreenTest, AfterTheChoiceOnlyContinueIsLeft) {
  Event event(4, rng_);
  event.Enter(player_);
  ftxui::Component screen = Make(event);
  event.ApplyChoice(player_, 0);

  EXPECT_FALSE(Shows(screen, "1. "));
  EXPECT_TRUE(Shows(screen, "Continue"));
  Press(screen, ftxui::Event::Character('1'));
  EXPECT_TRUE(chosen_.empty());
  Press(screen, ftxui::Event::Return);
  EXPECT_EQ(leaves_, 1);
}

TEST_F(NodeEventScreenTest, RestTellsHowMuchItHeals) {
  Rest rest(4, 20);
  ftxui::Component screen = Make(rest);

  EXPECT_TRUE(Shows(screen, "Campfire"));
  EXPECT_TRUE(Shows(screen, "recover up to 20 HP"));
  ASSERT_TRUE(Click(screen, "Continue"));
  EXPECT_EQ(leaves_, 1);
}

TEST_F(NodeEventScreenTest, DiceGameWithoutGoldSaysSo) {
  Entertainment dice(4, 10, rng_);
  dice.Enter(player_);
  ftxui::Component screen = Make(dice);

  EXPECT_TRUE(Shows(screen, "Dice Game"));
  EXPECT_TRUE(Shows(screen, "You cannot pay"));
}

TEST_F(NodeEventScreenTest, DiceGameShowsTheRollAndThePrize) {
  player_.GainGold(1000);
  Entertainment dice(4, 10, rng_);
  for (int roll = 0; roll < 32 && dice.GetReward() == 0; ++roll) {
    dice.Enter(player_);
  }
  ASSERT_GT(dice.GetReward(), 0);
  ftxui::Component screen = Make(dice);

  EXPECT_TRUE(Shows(screen, "roll a " + std::to_string(dice.GetLastRoll())));
  EXPECT_TRUE(Shows(screen, "You win! You gain " +
                                std::to_string(dice.GetReward()) + " gold."));
  EXPECT_FALSE(Shows(screen, "You lose"));
}

TEST_F(NodeEventScreenTest, DiceGameLossShowsTheGoldLost) {
  player_.GainGold(1000);
  Entertainment dice(4, 10, rng_);
  dice.Enter(player_);
  for (int roll = 0; roll < 32 && dice.GetReward() > 0; ++roll) {
    dice.Enter(player_);
  }
  ASSERT_EQ(dice.GetReward(), 0);
  ASSERT_GT(dice.GetLastRoll(), 0);
  ftxui::Component screen = Make(dice);

  EXPECT_TRUE(Shows(screen, "roll a " + std::to_string(dice.GetLastRoll())));
  EXPECT_TRUE(Shows(screen, "You lose! You lose 10 gold."));
  EXPECT_FALSE(Shows(screen, "You win"));
}

TEST_F(NodeEventScreenTest, ShrineShieldLastsThroughTheFirstEnemyTurn) {
  Event event(4, rng_);
  for (int roll = 0;
       roll < 32 && event.GetDescription() != "You find an ancient shrine.";
       ++roll) {
    event.Enter(player_);
  }
  ASSERT_EQ(event.GetDescription(), "You find an ancient shrine.");
  NodeEventScreenActions actions;
  actions.on_choose = [&](int index) { event.ApplyChoice(player_, index); };
  const auto screen =
      MakeNodeEventScreen(player_, event, 1, std::move(actions));

  EXPECT_TRUE(Shows(screen,
                    "2. Start your next battle with 10 extra shield (first "
                    "enemy turn only)"));
  Press(screen, ftxui::Event::Character('2'));
  ASSERT_EQ(player_.GetShield(), 10);

  Goblin goblin(1, 1);
  EmptyEnemy empty(1, 0);
  Combat combat(player_, {&goblin, &empty, &empty, &empty});
  combat.StartBattle();
  EXPECT_EQ(player_.GetShield(), 10);

  // A level-one goblin uses the same three-damage attack every turn.
  combat.EndRound();
  EXPECT_EQ(player_.GetHp(), 50);
  EXPECT_EQ(player_.GetShield(), 0);
  combat.EndRound();
  EXPECT_EQ(player_.GetHp(), 47);
}
