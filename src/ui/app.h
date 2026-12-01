#pragma once

#include <cstdint>
#include <functional>
#include <memory>

#include "ftxui/component/component_base.hpp"
#include "game/difficulty.h"
#include "game/game.h"
#include "game/game_state_machine.h"
#include "game/rng.h"
#include "ui/game_over_screen.h"

struct CombatLogSnapshot;

// Glue between the screens and the game: applies what the player chose to the
// Game, asks GameStateMachine which screen comes next and shows it.
class App {
 public:
  // on_exit runs when the player chooses Exit Game. It may be empty. seed
  // picks every run's seed, so the same seed replays the same runs.
  App(std::function<void()> on_exit, uint32_t seed);
  App(const App&) = delete;
  App& operator=(const App&) = delete;

  // The component a terminal loop runs. It calls back into this App, so the
  // App must outlive every use of it.
  ftxui::Component Root() const;

  GameScreen GetScreen() const;
  Difficulty GetDifficulty() const;
  // The current run, or null before New Game and after Game Over.
  const Game* GetGame() const;

 private:
  void ShowCurrentScreen();
  ftxui::Component MakeCurrentScreen();

  void StartRun();
  void EnterLevel(int id);
  // Leaves the battle screen once the battle is decided.
  void CheckBattleEnd();
  void FinishRun(GameOutcome outcome);

  GameStateMachine state_machine_;
  Difficulty difficulty_ = Difficulty::kSimple;
  std::function<void()> on_exit_;
  Rng seeds_;
  std::unique_ptr<Game> game_;
  std::shared_ptr<const CombatLogSnapshot> last_battle_log_;
  GameOutcome outcome_ = GameOutcome::kDefeat;
  ftxui::Component root_;
  GameScreen shown_screen_;
};
