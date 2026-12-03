#include "ui/app.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "level/level.h"
#include "level/level_type.h"
#include "ui/battle_screen.h"
#include "ui/combat_log_view.h"
#include "ui/exchange_card_screen.h"
#include "ui/floor_transition_screen.h"
#include "ui/inventory_screen.h"
#include "ui/load_game_screen.h"
#include "ui/loot_screen.h"
#include "ui/main_menu_screen.h"
#include "ui/map_screen.h"
#include "ui/new_game_screen.h"
#include "ui/node_event_screen.h"
#include "ui/settings_screen.h"
#include "ui/shop_screen.h"

namespace {

// Swaps screens when it draws, never inside a screen's callback. A key handler
// such as Esc runs while its own component is still handling the event, so
// replacing that component there would destroy it mid-call. FTXUI redraws
// after every event and posted task, so the swap is never more than one frame
// late.
class ScreenHost : public ftxui::ComponentBase {
 public:
  ScreenHost(std::function<void()> before_render,
             std::function<bool()> accepts_input)
      : before_render_(std::move(before_render)),
        accepts_input_(std::move(accepts_input)) {}

  bool OnEvent(ftxui::Event event) override {
    // A transition has happened, but OnRender has yet to replace the screen.
    return accepts_input_() && ComponentBase::OnEvent(std::move(event));
  }

  ftxui::Element OnRender() override {
    before_render_();
    return ComponentBase::OnRender();
  }

 private:
  std::function<void()> before_render_;
  std::function<bool()> accepts_input_;
};

}  // namespace

App::App(std::function<void()> on_exit, uint32_t seed)
    : on_exit_(std::move(on_exit)),
      seeds_(seed),
      root_(ftxui::Make<ScreenHost>(
          [this] { ShowCurrentScreen(); },
          [this] { return shown_screen_ == state_machine_.GetScreen(); })),
      shown_screen_(state_machine_.GetScreen()) {
  root_->Add(MakeCurrentScreen());
}

ftxui::Component App::Root() const { return root_; }

GameScreen App::GetScreen() const { return state_machine_.GetScreen(); }

Difficulty App::GetDifficulty() const { return difficulty_; }

const Game* App::GetGame() const { return game_.get(); }

void App::ShowCurrentScreen() {
  const GameScreen screen = state_machine_.GetScreen();
  if (screen == shown_screen_) {
    return;
  }
  root_->DetachAllChildren();
  root_->Add(MakeCurrentScreen());
  shown_screen_ = screen;
}

void App::StartRun() {
  last_battle_log_.reset();
  game_ = std::make_unique<Game>(difficulty_, seeds_.NextU32());
  state_machine_.Handle(GameEvent::kConfirmNewGame);
}

void App::EnterLevel(int id) {
  if (!game_->EnterLevel(id)) {
    return;
  }
  const Level& level = *game_->GetCurrentLevel();
  switch (level.GetType()) {
    case LevelType::kCombat:
      last_battle_log_.reset();
      state_machine_.Handle(level.IsFinalLevel() ? GameEvent::kEnterBossBattle
                                                 : GameEvent::kEnterBattle);
      return;
    case LevelType::kShop:
      state_machine_.Handle(GameEvent::kEnterShop);
      return;
    case LevelType::kRest:
    case LevelType::kEvent:
    case LevelType::kEntertainment:
      state_machine_.Handle(GameEvent::kEnterNodeEvent);
      return;
  }
}

void App::CheckBattleEnd() {
  const BattleResult result = game_->GetBattleResult();
  if (result == BattleResult::kNone || result == BattleResult::kOngoing) {
    return;
  }

  last_battle_log_ = std::make_shared<const CombatLogSnapshot>(
      CaptureCombatLogSnapshot(*game_->GetCombat()));
  if (result == BattleResult::kWon) {
    state_machine_.Handle(GameEvent::kWinBattle);
  } else {
    outcome_ = GameOutcome::kDefeat;
    state_machine_.Handle(GameEvent::kLoseBattle);
  }
}

void App::FinishRun(GameOutcome outcome) {
  outcome_ = outcome;
  state_machine_.Handle(GameEvent::kClearFinalFloor);
}

ftxui::Component App::MakeCurrentScreen() {
  const int heal_percent =
      Game::SettingsFor(difficulty_).combat.player_heal_percent;
  switch (state_machine_.GetScreen()) {
    case GameScreen::kMainMenu: {
      MainMenuActions actions;
      actions.on_new_game = [this] {
        state_machine_.Handle(GameEvent::kOpenNewGame);
      };
      actions.on_settings = [this] {
        state_machine_.Handle(GameEvent::kOpenSettings);
      };
      actions.on_exit = on_exit_;
      return MakeMainMenuScreen(std::move(actions));
    }

    case GameScreen::kSettings:
      return MakeSettingsScreen(
          difficulty_, [this] { state_machine_.Handle(GameEvent::kBack); });

    case GameScreen::kNewGame: {
      NewGameScreenActions actions;
      actions.on_start = [this] { StartRun(); };
      actions.on_back = [this] { state_machine_.Handle(GameEvent::kBack); };
      return MakeNewGameScreen(difficulty_, std::move(actions));
    }

    case GameScreen::kLoadGame:
      return MakeLoadGameScreen(
          [this] { state_machine_.Handle(GameEvent::kBack); });

    case GameScreen::kMap: {
      MapScreenActions actions;
      actions.on_enter_level = [this](int id) { EnterLevel(id); };
      actions.on_open_backpack = [this] {
        state_machine_.Handle(GameEvent::kOpenBackpack);
      };
      return MakeMapScreen(game_->GetPlayer(), game_->GetMap(),
                           game_->GetFloor(), std::move(actions));
    }

    case GameScreen::kNodeEvent: {
      NodeEventScreenActions actions;
      actions.on_choose = [this](int choice) {
        game_->ChooseEventOption(choice);
      };
      actions.on_leave = [this] {
        state_machine_.Handle(GameEvent::kSettleNodeEvent);
      };
      return MakeNodeEventScreen(game_->GetPlayer(), *game_->GetCurrentLevel(),
                                 game_->GetFloor(), std::move(actions));
    }

    case GameScreen::kBattle: {
      BattleScreenActions actions;
      actions.on_play_card = [this](int card, int target) {
        game_->PlayCard(card, target);
        CheckBattleEnd();
      };
      actions.on_end_turn = [this] {
        game_->EndTurn();
        CheckBattleEnd();
      };
      actions.on_open_deck = [this] {
        state_machine_.Handle(GameEvent::kOpenBackpack);
      };
      return MakeBattleScreen(game_->GetPlayer(), *game_->GetCombat(),
                              game_->GetFloor(), std::move(actions));
    }

    case GameScreen::kLoot: {
      LootScreenActions actions;
      actions.on_take_card = [this](int index) {
        if (game_->PickLootCard(index)) {
          state_machine_.Handle(GameEvent::kPickCard);
        }
      };
      actions.on_take_recovery = [this] { game_->TakeLootRecovery(); };
      actions.on_skip = [this] {
        game_->FinishLoot();
        state_machine_.Handle(GameEvent::kFinishLoot);
      };
      actions.on_open_backpack = [this] {
        state_machine_.Handle(GameEvent::kOpenBackpack);
      };
      return WithPostBattleLog(
          MakeLootScreen(game_->GetLootGold(), game_->GetLootCards(),
                         game_->GetLootOffer(), std::move(actions),
                         heal_percent),
          last_battle_log_);
    }

    case GameScreen::kExchangeCard: {
      ExchangeCardScreenActions actions;
      actions.on_exchange = [this](int deck_index) {
        if (game_->ConfirmExchange(deck_index)) {
          state_machine_.Handle(GameEvent::kConfirmExchange);
        }
      };
      actions.on_cancel = [this] {
        game_->CancelExchange();
        state_machine_.Handle(GameEvent::kBack);
      };
      return MakeExchangeCardScreen(*game_->GetPendingCard(),
                                    game_->GetPlayer().GetDeck(),
                                    std::move(actions), heal_percent);
    }

    case GameScreen::kShop: {
      ShopScreenActions actions;
      actions.on_buy_card = [this](int index) {
        if (game_->PickShopCard(index)) {
          state_machine_.Handle(GameEvent::kBuyCard);
        }
      };
      actions.on_buy_heal = [this] { game_->BuyHeal(); };
      actions.on_leave = [this] {
        state_machine_.Handle(GameEvent::kLeaveShop);
      };
      actions.on_open_backpack = [this] {
        state_machine_.Handle(GameEvent::kOpenBackpack);
      };
      return MakeShopScreen(game_->GetPlayer(), *game_->GetShop(),
                            game_->GetFloor(), std::move(actions),
                            heal_percent);
    }

    case GameScreen::kInventory:
      return MakeInventoryScreen(
          game_->GetPlayer(),
          [this] { state_machine_.Handle(GameEvent::kBack); }, heal_percent);

    case GameScreen::kFloorTransition:
      return MakeFloorTransitionScreen(
          game_->GetFloor(), game_->IsFinalFloor(), [this] {
            if (game_->IsFinalFloor()) {
              FinishRun(GameOutcome::kVictory);
            } else if (game_->NextFloor()) {
              state_machine_.Handle(GameEvent::kNextFloor);
            }
          },
          Game::SettingsFor(game_->GetDifficulty()).boss_heal_percent);

    case GameScreen::kGameOver: {
      auto back = [this] {
        if (state_machine_.Handle(GameEvent::kBack)) {
          game_.reset();
          last_battle_log_.reset();
        }
      };
      const std::vector<std::string> no_enemies;
      const auto& enemy_names =
          last_battle_log_ ? last_battle_log_->enemy_names : no_enemies;
      return WithPostBattleLog(
          MakeGameOverScreen(outcome_, game_->GetPlayer().GetTotalGoldGained(),
                             game_->GetFloor(), std::move(back), enemy_names),
          last_battle_log_);
    }
  }
  throw std::logic_error("App has no screen for the current state");
}
