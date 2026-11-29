#include "ui/app.h"

#include <cstdint>

#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "game/difficulty.h"
#include "game/game.h"
#include "game/game_state_machine.h"
#include "gtest/gtest.h"
#include "ui/screen_text.h"

namespace {

constexpr uint32_t kSeed = 99;

}  // namespace

class AppTest : public testing::Test {
 protected:
  AppTest() : app_([this] { ++exits_; }, kSeed), root_(app_.Root()) {}

  void OpenSettings() { ASSERT_TRUE(Click(root_, "Settings")); }

  void StartRun() {
    ASSERT_TRUE(Click(root_, "New Game"));
    ASSERT_TRUE(Click(root_, "Start"));
    ASSERT_EQ(app_.GetScreen(), GameScreen::kMap);
  }

  int exits_ = 0;
  App app_;
  ftxui::Component root_;
};

TEST_F(AppTest, StartsOnTheMainMenu) {
  EXPECT_EQ(app_.GetScreen(), GameScreen::kMainMenu);
  EXPECT_TRUE(Shows(root_, "Dragon And The Knight"));
}

TEST_F(AppTest, SettingsButtonOpensSettings) {
  OpenSettings();

  EXPECT_EQ(app_.GetScreen(), GameScreen::kSettings);
  EXPECT_TRUE(Shows(root_, "Game Level"));
  EXPECT_FALSE(Shows(root_, "Dragon And The Knight"));
}

TEST_F(AppTest, EscapeInSettingsReturnsToTheMainMenu) {
  OpenSettings();
  Press(root_, ftxui::Event::Escape);

  EXPECT_EQ(app_.GetScreen(), GameScreen::kMainMenu);
  EXPECT_TRUE(Shows(root_, "Dragon And The Knight"));
}

TEST_F(AppTest, BackButtonInSettingsReturnsToTheMainMenu) {
  OpenSettings();
  ASSERT_TRUE(Click(root_, "Back"));

  EXPECT_EQ(app_.GetScreen(), GameScreen::kMainMenu);
  EXPECT_TRUE(Shows(root_, "Dragon And The Knight"));
}

TEST_F(AppTest, StartsOnSimpleDifficulty) {
  EXPECT_EQ(app_.GetDifficulty(), Difficulty::kSimple);
}

TEST_F(AppTest, ChosenDifficultyIsKeptAfterLeavingSettings) {
  OpenSettings();
  ASSERT_TRUE(Click(root_, "Hard"));
  Press(root_, ftxui::Event::Escape);

  EXPECT_EQ(app_.GetDifficulty(), Difficulty::kHard);
}

TEST_F(AppTest, SettingsReopensOnTheChosenDifficulty) {
  OpenSettings();
  ASSERT_TRUE(Click(root_, "Hard"));
  Press(root_, ftxui::Event::Escape);

  OpenSettings();
  Press(root_, ftxui::Event::ArrowLeft);

  EXPECT_EQ(app_.GetDifficulty(), Difficulty::kNormal);
}

TEST_F(AppTest, ExitGameCallsOnExitOnce) {
  ASSERT_TRUE(Click(root_, "Exit Game"));

  EXPECT_EQ(exits_, 1);
}

TEST_F(AppTest, ExitGameWithoutOnExitDoesNothing) {
  App app({}, kSeed);
  ftxui::Component root = app.Root();

  EXPECT_NO_THROW(Click(root, "Exit Game"));
  EXPECT_EQ(app.GetScreen(), GameScreen::kMainMenu);
}

TEST_F(AppTest, NewGameShowsTheDifficultyAndBackReturns) {
  ASSERT_TRUE(Click(root_, "New Game"));
  EXPECT_EQ(app_.GetScreen(), GameScreen::kNewGame);
  EXPECT_TRUE(Shows(root_, "Difficulty: Simple"));

  Press(root_, ftxui::Event::Escape);
  EXPECT_EQ(app_.GetScreen(), GameScreen::kMainMenu);
  EXPECT_EQ(app_.GetGame(), nullptr);
}

TEST_F(AppTest, LoadGameSaysThereIsNoSaveAndBackReturns) {
  ASSERT_TRUE(Click(root_, "Load Game"));
  EXPECT_EQ(app_.GetScreen(), GameScreen::kLoadGame);
  EXPECT_TRUE(Shows(root_, "No saved run."));

  ASSERT_TRUE(Click(root_, "Back"));
  EXPECT_EQ(app_.GetScreen(), GameScreen::kMainMenu);
}

TEST_F(AppTest, StartBeginsARunOnTheChosenDifficulty) {
  OpenSettings();
  ASSERT_TRUE(Click(root_, "Hard"));
  Press(root_, ftxui::Event::Escape);

  StartRun();

  ASSERT_NE(app_.GetGame(), nullptr);
  EXPECT_EQ(app_.GetGame()->GetDifficulty(), Difficulty::kHard);
  EXPECT_TRUE(Shows(root_, "Floor 1"));
  EXPECT_TRUE(Shows(root_, "Dragon"));
}

TEST_F(AppTest, BackpackOpensFromTheMapAndReturnsToIt) {
  StartRun();

  Press(root_, ftxui::Event::Character('b'));
  EXPECT_EQ(app_.GetScreen(), GameScreen::kInventory);
  EXPECT_TRUE(Shows(root_, "Deck ("));

  Press(root_, ftxui::Event::Escape);
  EXPECT_EQ(app_.GetScreen(), GameScreen::kMap);
}

TEST_F(AppTest, FirstPathStartsABattle) {
  StartRun();

  Press(root_, ftxui::Event::Character('1'));

  EXPECT_EQ(app_.GetScreen(), GameScreen::kBattle);
  EXPECT_TRUE(Shows(root_, "End Turn"));
  EXPECT_TRUE(Shows(root_, "3/10"));
}

TEST_F(AppTest, DeckOpensFromBattleAndReturnsToIt) {
  StartRun();
  Press(root_, ftxui::Event::Character('1'));

  Press(root_, ftxui::Event::Character('b'));
  EXPECT_EQ(app_.GetScreen(), GameScreen::kInventory);
  Press(root_, ftxui::Event::Escape);
  EXPECT_EQ(app_.GetScreen(), GameScreen::kBattle);
}

// A second key press can reach the old screen before the next redraw swaps it
// out. The state machine ignores it, so the player stays on the main menu.
TEST_F(AppTest, SecondEscapeBeforeRedrawIsIgnored) {
  OpenSettings();
  Draw(root_);

  root_->OnEvent(ftxui::Event::Escape);
  root_->OnEvent(ftxui::Event::Escape);

  EXPECT_EQ(app_.GetScreen(), GameScreen::kMainMenu);
  EXPECT_TRUE(Shows(root_, "Dragon And The Knight"));
}

TEST_F(AppTest, SecondStartBeforeRedrawIsIgnored) {
  ASSERT_TRUE(Click(root_, "New Game"));
  Draw(root_);

  ASSERT_TRUE(root_->OnEvent(ftxui::Event::Return));
  ASSERT_EQ(app_.GetScreen(), GameScreen::kMap);
  EXPECT_FALSE(root_->OnEvent(ftxui::Event::Return));
  EXPECT_EQ(app_.GetScreen(), GameScreen::kMap);
}
