#include "ui/game_over_screen.h"

#include <optional>

#include "combat/combat.h"
#include "enemy/empty_enemy.h"
#include "enemy/goblin.h"
#include "enemy/slime.h"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/screen/color.hpp"
#include "ftxui/screen/screen.hpp"
#include "gtest/gtest.h"
#include "player/player.h"
#include "ui/combat_log_view.h"
#include "ui/screen_text.h"

TEST(GameOverScreenTest, VictoryShowsWinAndTheRunTotals) {
  ftxui::Component screen =
      MakeGameOverScreen(GameOutcome::kVictory, 42, 4, {}, {"Dragon King"});

  EXPECT_TRUE(Shows(screen, "You Win"));
  EXPECT_FALSE(Shows(screen, "You Lose"));
  EXPECT_TRUE(Shows(screen, "Total Gold Gain: 42"));
  EXPECT_TRUE(Shows(screen, "Reached Floor 4"));
  EXPECT_FALSE(Shows(screen, "Defeated by"));
}

TEST(GameOverScreenTest, DefeatShowsLose) {
  ftxui::Component screen = MakeGameOverScreen(GameOutcome::kDefeat, 0, 1, {});

  EXPECT_TRUE(Shows(screen, "You Lose"));
  EXPECT_FALSE(Shows(screen, "You Win"));
  EXPECT_FALSE(Shows(screen, "Defeated by"));
}

TEST(GameOverScreenTest, DefeatListsTheOriginalEnemiesInSlotOrder) {
  Player player("Knight", 50, 1);
  Goblin defeated_captain(2, 1), captain(2, 2);
  EmptyEnemy empty(2, 0);
  Slime slime(1, 3);
  defeated_captain.TakeDamage(defeated_captain.GetHp());
  ASSERT_FALSE(defeated_captain.IsAlive());
  const Combat combat(player, {&defeated_captain, &empty, &captain, &slime});
  const auto snapshot = CaptureCombatLogSnapshot(combat);
  const auto screen =
      MakeGameOverScreen(GameOutcome::kDefeat, 0, 2, {}, snapshot.enemy_names);

  EXPECT_TRUE(Shows(screen, "Reached Floor 2"));
  EXPECT_TRUE(
      Shows(screen, "Defeated by Goblin Captain, Goblin Captain, Slime"));
}

TEST(GameOverScreenTest, DefeatNamesTheBossWithoutEmptySlots) {
  const auto screen = MakeGameOverScreen(GameOutcome::kDefeat, 0, 3, {},
                                         {"Dragon King", "", "", ""});
  EXPECT_TRUE(Shows(screen, "Defeated by Dragon King"));
  EXPECT_FALSE(Shows(screen, "Dragon King,"));
}

TEST(GameOverScreenTest, EnterOnTheButtonGoesToMainMenu) {
  int backs = 0;
  ftxui::Component screen =
      MakeGameOverScreen(GameOutcome::kDefeat, 0, 1, [&backs] { ++backs; });

  Press(screen, ftxui::Event::Return);
  EXPECT_EQ(backs, 1);
}

TEST(GameOverScreenTest, ClickingTheButtonGoesToMainMenu) {
  int backs = 0;
  ftxui::Component screen =
      MakeGameOverScreen(GameOutcome::kVictory, 0, 1, [&backs] { ++backs; });

  ASSERT_TRUE(Click(screen, "Back to Main Menu"));
  EXPECT_EQ(backs, 1);
}

TEST(GameOverScreenTest, EscapeGoesToMainMenu) {
  int backs = 0;
  ftxui::Component screen =
      MakeGameOverScreen(GameOutcome::kVictory, 0, 1, [&backs] { ++backs; });

  Press(screen, ftxui::Event::Escape);
  EXPECT_EQ(backs, 1);
}

TEST(GameOverScreenTest, BackWithoutCallbackDoesNotThrow) {
  ftxui::Component screen = MakeGameOverScreen(GameOutcome::kVictory, 0, 1, {});
  Draw(screen);
  EXPECT_NO_THROW(screen->OnEvent(ftxui::Event::Return));
}

// The colour is the only cue besides the words, so both are part of the
// design: green for a win, red for a loss.
TEST(GameOverScreenTest, OutcomeIsColouredGreenForWinRedForLoss) {
  ftxui::Screen win = Draw(MakeGameOverScreen(GameOutcome::kVictory, 0, 1, {}));
  std::optional<CellPosition> win_at = FindText(win, "You Win");
  ASSERT_TRUE(win_at.has_value());
  EXPECT_EQ(win.CellAt(win_at->x, win_at->y).foreground_color,
            ftxui::Color(ftxui::Color::Green));

  ftxui::Screen loss = Draw(MakeGameOverScreen(GameOutcome::kDefeat, 0, 1, {}));
  std::optional<CellPosition> loss_at = FindText(loss, "You Lose");
  ASSERT_TRUE(loss_at.has_value());
  EXPECT_EQ(loss.CellAt(loss_at->x, loss_at->y).foreground_color,
            ftxui::Color(ftxui::Color::Red));
}

TEST(GameOverScreenTest, OtherKeysDoNothing) {
  int backs = 0;
  ftxui::Component screen =
      MakeGameOverScreen(GameOutcome::kVictory, 0, 1, [&backs] { ++backs; });

  Press(screen, ftxui::Event::Character('x'));
  Press(screen, ftxui::Event::ArrowDown);
  EXPECT_EQ(backs, 0);
}
