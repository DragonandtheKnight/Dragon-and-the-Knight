#include "ui/app.h"

#include <cstdint>
#include <string>
#include <vector>

#include "combat/combat.h"
#include "combat/combat_log.h"
#include "enemy/enemy.h"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "game/difficulty.h"
#include "game/game.h"
#include "game/game_state_machine.h"
#include "gtest/gtest.h"
#include "level/level.h"
#include "level/level_type.h"
#include "level/shop.h"
#include "map/floor_map.h"
#include "ui/screen_text.h"
#include "ui/widgets.h"

namespace {

constexpr uint32_t kSeed = 99;

}  // namespace

class AppTest : public testing::Test {
 protected:
  explicit AppTest(uint32_t seed = kSeed)
      : app_([this] { ++exits_; }, seed), root_(app_.Root()) {}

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

class PostBattleLogAppTest : public AppTest {
 protected:
  PostBattleLogAppTest() : AppTest(1) {}

  void StartFirstBattle() {
    ASSERT_NO_FATAL_FAILURE(StartRun());
    Press(root_, ftxui::Event::Character('1'));
    ASSERT_EQ(app_.GetScreen(), GameScreen::kBattle);
  }

  void WinWithStrike() {
    const Combat& combat = *app_.GetGame()->GetCombat();
    Enemy* target = combat.GetEnemy(0);
    ASSERT_GT(target->GetHp(), 2);
    target->TakeDamage(target->GetHp() - 2);
    for (int slot = 1; slot < Combat::kMaxEnemySlots; ++slot) {
      Enemy* enemy = combat.GetEnemy(slot);
      if (enemy->IsAlive()) {
        enemy->TakeDamage(enemy->GetHp());
      }
    }
    ASSERT_TRUE(Click(root_, "Strike"));
    Press(root_, ftxui::Event::Return);
    ASSERT_EQ(app_.GetScreen(), GameScreen::kLoot);
  }

  void ReachNextBattle() {
    // Each visited map node takes at most two screen transitions.
    for (int step = 0; step < 2 * FloorMap::kBossId; ++step) {
      SCOPED_TRACE(step);
      switch (app_.GetScreen()) {
        case GameScreen::kMap:
          Press(root_, ftxui::Event::Character('1'));
          ASSERT_NE(app_.GetScreen(), GameScreen::kMap);
          break;
        case GameScreen::kShop:
          Press(root_, ftxui::Event::Escape);
          break;
        case GameScreen::kNodeEvent:
          if (!Click(root_, "Continue")) {
            ASSERT_TRUE(Click(root_, "Leave"));
          }
          break;
        case GameScreen::kBattle:
          return;
        case GameScreen::kFloorTransition:
          ASSERT_TRUE(Click(root_, "Continue"));
          break;
        default:
          FAIL() << "Unexpected screen on the way to the next battle";
      }
    }
    FAIL() << "The map route did not reach another battle";
  }

  void ReachFinalBoss() {
    ASSERT_NO_FATAL_FAILURE(StartRun());
    for (int battle = 0; battle < Game::kFloors * FloorMap::kBossId; ++battle) {
      SCOPED_TRACE(battle);
      ASSERT_NO_FATAL_FAILURE(ReachNextBattle());
      if (app_.GetGame()->IsFinalFloor() && app_.GetGame()->IsBossBattle()) {
        return;
      }
      ASSERT_NO_FATAL_FAILURE(WinWithStrike());
      ASSERT_TRUE(Click(root_, "Skip"));
    }
    FAIL() << "The map route did not reach the final boss";
  }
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

TEST_F(AppTest, MainMenuDoesNotOfferLoadGame) {
  EXPECT_EQ(app_.GetScreen(), GameScreen::kMainMenu);
  EXPECT_FALSE(Shows(root_, "Load Game"));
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
  EXPECT_TRUE(Shows(root_, "Strike"));
  EXPECT_TRUE(Shows(root_, "Defend"));
  EXPECT_FALSE(Shows(root_, "No cards left"));
}

TEST_F(AppTest, DeckOpensFromBattleAndReturnsToIt) {
  StartRun();
  Press(root_, ftxui::Event::Character('1'));

  Press(root_, ftxui::Event::Character('b'));
  EXPECT_EQ(app_.GetScreen(), GameScreen::kInventory);
  Press(root_, ftxui::Event::Escape);
  EXPECT_EQ(app_.GetScreen(), GameScreen::kBattle);
}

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

TEST_F(PostBattleLogAppTest, LootShowsTheFinalCardDamageAndDefeat) {
  ASSERT_NO_FATAL_FAILURE(StartFirstBattle());
  const Combat& combat = *app_.GetGame()->GetCombat();
  const std::string enemy_name =
      EnemyDisplayName(combat.GetEnemy(0)->GetName());
  ASSERT_FALSE(enemy_name.empty());
  const std::string target = "Player -> " + enemy_name + " #1: ";
  ASSERT_NO_FATAL_FAILURE(WinWithStrike());

  ASSERT_TRUE(Click(root_, "View Combat Log"));

  const auto screen = Draw(root_);
  const auto card = FindText(screen, "Player plays Strike");
  const auto damage = FindText(screen, target + "-2 HP");
  const auto defeat = FindText(screen, target + "defeated");
  ASSERT_TRUE(card && damage && defeat);
  EXPECT_LT(card->y, damage->y);
  EXPECT_LT(damage->y, defeat->y);
  EXPECT_EQ(app_.GetScreen(), GameScreen::kLoot);
}

TEST_F(PostBattleLogAppTest, GameOverShowsTheFinalEnemyActionAndDamage) {
  ASSERT_NO_FATAL_FAILURE(StartFirstBattle());
  std::string enemy_names;
  const Combat& combat = *app_.GetGame()->GetCombat();
  for (int slot = 0; slot < Combat::kMaxEnemySlots; ++slot) {
    const Enemy& enemy = *combat.GetEnemy(slot);
    if (enemy.IsEmpty()) {
      continue;
    }
    if (!enemy_names.empty()) {
      enemy_names += ", ";
    }
    enemy_names += EnemyDisplayName(enemy.GetName());
  }
  for (int turn = 0; turn < 80 && app_.GetScreen() == GameScreen::kBattle;
       ++turn) {
    Press(root_, ftxui::Event::Character('e'));
  }
  ASSERT_EQ(app_.GetScreen(), GameScreen::kGameOver);
  ASSERT_TRUE(Shows(root_, "You Lose"));
  EXPECT_TRUE(Shows(root_, "Reached Floor 1"));
  EXPECT_TRUE(Shows(root_, "Defeated by " + enemy_names));
  const auto& entries = app_.GetGame()->GetCombat()->GetLog().GetEntries();
  auto hit = entries.rbegin();
  while (hit != entries.rend() && (hit->type != CombatLogEventType::kDamage ||
                                   hit->target != CombatLogTarget::kPlayer)) {
    ++hit;
  }
  ASSERT_NE(hit, entries.rend());
  ASSERT_TRUE(hit->source_enemy_slot.has_value());

  ASSERT_TRUE(Click(root_, "View Combat Log"));

  const auto screen = Draw(root_);
  const std::string slot = "#" + std::to_string(*hit->source_enemy_slot + 1);
  // Earlier rounds may log the same lines, so check the last action.
  const std::string action_text = slot + " uses " + hit->action_name;
  auto action = FindText(screen, action_text);
  ASSERT_TRUE(action);
  while (const auto next = FindText(screen, action_text, action->y + 1)) {
    action = next;
  }
  EXPECT_TRUE(FindText(
      screen, slot + " -> Player: -" + std::to_string(hit->amount) + " HP",
      action->y + 1));

  const std::string latest_page = PlainText(screen);
  Press(root_, ftxui::Event::PageUp);
  EXPECT_NE(PlainText(Draw(root_)), latest_page);
  Press(root_, ftxui::Event::PageDown);
  EXPECT_EQ(PlainText(Draw(root_)), latest_page);
  Press(root_, ftxui::Event::PageUp);
  Press(root_, ftxui::Event::End);
  EXPECT_EQ(PlainText(Draw(root_)), latest_page);

  Press(root_, ftxui::Event::Return);
  ASSERT_EQ(app_.GetScreen(), GameScreen::kGameOver);
  EXPECT_TRUE(Shows(root_, "Combat Log"));
  Press(root_, ftxui::Event::Escape);
  EXPECT_EQ(app_.GetScreen(), GameScreen::kGameOver);
  EXPECT_TRUE(Shows(root_, "You Lose"));
  Press(root_, ftxui::Event::Return);
  EXPECT_EQ(app_.GetScreen(), GameScreen::kMainMenu);
}

TEST_F(PostBattleLogAppTest, LookingAtTheLogDoesNotClaimOrSkipLoot) {
  ASSERT_NO_FATAL_FAILURE(StartFirstBattle());
  ASSERT_NO_FATAL_FAILURE(WinWithStrike());
  const Game& game = *app_.GetGame();
  const int gold = game.GetPlayer().GetGold();
  const auto count = game.GetLootCards().size();
  ASSERT_GT(count, 1u);
  const std::string reward = game.GetLootCards()[1].GetName();
  ASSERT_NE(reward, game.GetLootCards().front().GetName());

  Press(root_, ftxui::Event::ArrowRight);
  ASSERT_TRUE(Click(root_, "View Combat Log"));
  Press(root_, ftxui::Event::Return);
  Press(root_, ftxui::Event::Character('s'));
  Press(root_, ftxui::Event::Character('b'));
  ASSERT_EQ(app_.GetScreen(), GameScreen::kLoot);
  EXPECT_EQ(game.GetPendingCard(), nullptr);
  EXPECT_EQ(game.GetPlayer().GetGold(), gold);
  EXPECT_EQ(game.GetLootCards().size(), count);

  Press(root_, ftxui::Event::Escape);
  Press(root_, ftxui::Event::Return);
  ASSERT_EQ(app_.GetScreen(), GameScreen::kExchangeCard);
  ASSERT_NE(game.GetPendingCard(), nullptr);
  EXPECT_EQ(game.GetPendingCard()->GetName(), reward);
  Press(root_, ftxui::Event::Return);
  EXPECT_EQ(app_.GetScreen(), GameScreen::kLoot);
  EXPECT_TRUE(game.GetLootCards().empty());
  EXPECT_EQ(game.GetPlayer().GetDeck().GetCards().back().GetName(), reward);
  EXPECT_TRUE(Shows(root_, "View Combat Log"));
  Press(root_, ftxui::Event::Character('l'));
  EXPECT_TRUE(Shows(root_, "Player plays Strike"));
  Press(root_, ftxui::Event::Escape);
  ASSERT_TRUE(Click(root_, "Continue"));
  EXPECT_EQ(app_.GetScreen(), GameScreen::kMap);
  EXPECT_EQ(game.GetCombat(), nullptr);
}

TEST_F(PostBattleLogAppTest, NextBattleStartsWithOnlyItsOwnRoundMarker) {
  ASSERT_NO_FATAL_FAILURE(StartFirstBattle());
  ASSERT_NO_FATAL_FAILURE(WinWithStrike());
  ASSERT_TRUE(Click(root_, "Skip"));
  ASSERT_EQ(app_.GetScreen(), GameScreen::kMap);
  ASSERT_EQ(app_.GetGame()->GetCombat(), nullptr);

  ASSERT_NO_FATAL_FAILURE(ReachNextBattle());

  ASSERT_EQ(app_.GetScreen(), GameScreen::kBattle);
  const auto& entries = app_.GetGame()->GetCombat()->GetLog().GetEntries();
  ASSERT_EQ(entries.size(), 1u);
  EXPECT_EQ(entries.front().type, CombatLogEventType::kRoundStarted);
  EXPECT_EQ(entries.front().round_number, 1);
  EXPECT_TRUE(Shows(root_, "Round 1"));
  EXPECT_FALSE(Shows(root_, "Player plays Strike"));
  EXPECT_FALSE(Shows(root_, "View Combat Log"));
}

TEST_F(PostBattleLogAppTest, FinalVictoryKeepsTheBossLogUntilANewRun) {
  ASSERT_NO_FATAL_FAILURE(ReachFinalBoss());
  ASSERT_TRUE(Shows(root_, "Dragon King"));
  ASSERT_NO_FATAL_FAILURE(WinWithStrike());

  ASSERT_EQ(app_.GetScreen(), GameScreen::kLoot);
  ASSERT_TRUE(Shows(root_, "View Combat Log"));
  ASSERT_TRUE(Click(root_, "Skip"));
  ASSERT_EQ(app_.GetScreen(), GameScreen::kFloorTransition);
  ASSERT_EQ(app_.GetGame()->GetCombat(), nullptr);
  ASSERT_TRUE(Click(root_, "Continue"));
  ASSERT_EQ(app_.GetScreen(), GameScreen::kGameOver);
  ASSERT_TRUE(Shows(root_, "You Win"));

  ASSERT_TRUE(Click(root_, "View Combat Log"));
  const auto screen = Draw(root_);
  const auto card = FindText(screen, "Player plays Strike");
  const auto damage = FindText(screen, "Player -> Dragon King #1: -2 HP");
  const auto defeat = FindText(screen, "Player -> Dragon King #1: defeated");
  ASSERT_TRUE(card && damage && defeat);
  EXPECT_LT(card->y, damage->y);
  EXPECT_LT(damage->y, defeat->y);

  Press(root_, ftxui::Event::Escape);
  ASSERT_TRUE(Click(root_, "Back to Main Menu"));
  ASSERT_EQ(app_.GetGame(), nullptr);
  ASSERT_EQ(app_.GetScreen(), GameScreen::kMainMenu);
  ASSERT_NO_FATAL_FAILURE(StartFirstBattle());
  const auto& entries = app_.GetGame()->GetCombat()->GetLog().GetEntries();
  ASSERT_EQ(entries.size(), 1u);
  EXPECT_EQ(entries.front().type, CombatLogEventType::kRoundStarted);
  EXPECT_EQ(entries.front().round_number, 1);
  EXPECT_FALSE(Shows(root_, "Dragon King #1: defeated"));
}

TEST_F(PostBattleLogAppTest, MultiTurnBattleCardTargetCancelDeckAndLog) {
  ASSERT_NO_FATAL_FAILURE(StartFirstBattle());

  for (int turn = 0; turn < 3 && app_.GetScreen() == GameScreen::kBattle;
       ++turn) {
    if (Click(root_, "Strike")) {
      ASSERT_TRUE(Shows(root_, "Choose a target"));
      Press(root_, ftxui::Event::Escape);
      EXPECT_FALSE(Shows(root_, "Choose a target"));
    }
    if (Click(root_, "Defend")) {
      EXPECT_EQ(app_.GetScreen(), GameScreen::kBattle);
    }
    if (Click(root_, "Strike")) {
      Press(root_, ftxui::Event::Return);
    }
    if (app_.GetScreen() != GameScreen::kBattle) {
      break;
    }
    Press(root_, ftxui::Event::Character('b'));
    ASSERT_EQ(app_.GetScreen(), GameScreen::kInventory);
    Press(root_, ftxui::Event::Escape);
    ASSERT_EQ(app_.GetScreen(), GameScreen::kBattle);

    Press(root_, ftxui::Event::PageUp);
    Press(root_, ftxui::Event::PageDown);
    Press(root_, ftxui::Event::End);
    Press(root_, ftxui::Event::Character('e'));
  }

  for (int draw = 0; draw < 4 && app_.GetScreen() == GameScreen::kBattle &&
                     !Shows(root_, "Strike");
       ++draw) {
    Press(root_, ftxui::Event::Character('e'));
  }
  if (app_.GetScreen() == GameScreen::kBattle) {
    ASSERT_NO_FATAL_FAILURE(WinWithStrike());
  }
  ASSERT_EQ(app_.GetScreen(), GameScreen::kLoot);
  Press(root_, ftxui::Event::Character('l'));
  EXPECT_TRUE(Shows(root_, "Combat Log"));
  Press(root_, ftxui::Event::PageUp);
  Press(root_, ftxui::Event::End);
  Press(root_, ftxui::Event::Escape);
  ASSERT_TRUE(Click(root_, "Skip"));
  EXPECT_EQ(app_.GetScreen(), GameScreen::kMap);
}

TEST_F(PostBattleLogAppTest,
       ShopFlowExercisesHealBackpackExchangeCancelAndConfirm) {
  ASSERT_NO_FATAL_FAILURE(StartRun());
  bool exercised_shop = false;
  for (int step = 0;
       step < Game::kFloors * 2 * FloorMap::kBossId && !exercised_shop;
       ++step) {
    SCOPED_TRACE(step);
    switch (app_.GetScreen()) {
      case GameScreen::kMap: {
        const FloorMap& map = app_.GetGame()->GetMap();
        const std::vector<int> paths = map.GetAvailablePaths();
        ASSERT_FALSE(paths.empty());
        int chosen = 1;
        for (int i = 0; i < static_cast<int>(paths.size()); ++i) {
          if (map.GetLevel(paths[i])->GetType() == LevelType::kShop) {
            chosen = i + 1;
            break;
          }
        }
        Press(root_,
              ftxui::Event::Character(static_cast<char>('0' + chosen)));
        break;
      }
      case GameScreen::kBattle:
        for (int wait = 0;
             wait < 3 && app_.GetScreen() == GameScreen::kBattle &&
             app_.GetGame()->GetPlayer().GetHp() ==
                 app_.GetGame()->GetPlayer().GetMaxHp();
             ++wait) {
          Press(root_, ftxui::Event::Character('e'));
        }
        for (int draw = 0;
             draw < 4 && app_.GetScreen() == GameScreen::kBattle &&
             !Shows(root_, "Strike");
             ++draw) {
          Press(root_, ftxui::Event::Character('e'));
        }
        ASSERT_NO_FATAL_FAILURE(WinWithStrike());
        ASSERT_TRUE(Click(root_, "Skip"));
        break;
      case GameScreen::kNodeEvent:
        if (!Click(root_, "Continue")) {
          ASSERT_TRUE(Click(root_, "Leave"));
        }
        break;
      case GameScreen::kFloorTransition:
        ASSERT_TRUE(Click(root_, "Continue"));
        break;
      case GameScreen::kShop: {
        const Game& game = *app_.GetGame();
        const Shop* shop = game.GetShop();
        ASSERT_NE(shop, nullptr);
        int affordable_index = -1;
        for (int i = 0; i < static_cast<int>(shop->GetPrices().size()); ++i) {
          if (game.GetPlayer().GetGold() >=
              shop->GetPrices()[i] + Game::kHealPrice) {
            affordable_index = i;
            break;
          }
        }
        if (affordable_index < 0) {
          Press(root_, ftxui::Event::Escape);
          break;
        }

        Press(root_, ftxui::Event::Character('b'));
        ASSERT_EQ(app_.GetScreen(), GameScreen::kInventory);
        Press(root_, ftxui::Event::Escape);
        ASSERT_EQ(app_.GetScreen(), GameScreen::kShop);

        const int gold_before_heal = game.GetPlayer().GetGold();
        const int hp_before_heal = game.GetPlayer().GetHp();
        ASSERT_LT(hp_before_heal, game.GetPlayer().GetMaxHp());
        ASSERT_TRUE(Click(root_, "Heal 15 HP"));
        EXPECT_EQ(game.GetPlayer().GetGold(),
                  gold_before_heal - Game::kHealPrice);
        EXPECT_GT(game.GetPlayer().GetHp(), hp_before_heal);

        const std::string offer_name =
            shop->GetCards()[affordable_index].GetName();
        auto pick_offer = [&] {
          for (int i = 0; i < affordable_index; ++i) {
            Press(root_, ftxui::Event::ArrowRight);
          }
          Press(root_, ftxui::Event::Return);
        };

        // Pick, then cancel the exchange.
        Press(root_, ftxui::Event::Character('b'));
        Press(root_, ftxui::Event::Escape);
        pick_offer();
        ASSERT_EQ(app_.GetScreen(), GameScreen::kExchangeCard);
        Press(root_, ftxui::Event::Escape);
        ASSERT_EQ(app_.GetScreen(), GameScreen::kShop);
        EXPECT_EQ(game.GetPendingCard(), nullptr);

        // Pick again and confirm the exchange.
        pick_offer();
        ASSERT_EQ(app_.GetScreen(), GameScreen::kExchangeCard);
        Press(root_, ftxui::Event::Return);
        ASSERT_EQ(app_.GetScreen(), GameScreen::kShop);
        EXPECT_EQ(game.GetPlayer().GetDeck().GetCards().back().GetName(),
                  offer_name);

        Press(root_, ftxui::Event::Escape);
        ASSERT_EQ(app_.GetScreen(), GameScreen::kMap);
        exercised_shop = true;
        break;
      }
      default:
        FAIL() << "Unexpected screen while looking for a shop";
    }
  }
  EXPECT_TRUE(exercised_shop);
}
