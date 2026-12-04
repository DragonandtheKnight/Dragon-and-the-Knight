#include "ui/node_event_screen.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/color.hpp"
#include "level/entertainment.h"
#include "level/event.h"
#include "level/level.h"
#include "level/level_type.h"
#include "level/rest.h"
#include "player/player.h"
#include "ui/widgets.h"

namespace {

// More than any event offers; slots past the last choice are hidden.
constexpr int kMaxChoices = 4;

const std::vector<std::string>& ChoicesOf(const Level& level) {
  static const std::vector<std::string> kNone;
  if (level.GetType() != LevelType::kEvent) {
    return kNone;
  }
  return static_cast<const Event&>(level).GetChoices();
}

std::string TitleOf(const Level& level) {
  switch (level.GetType()) {
    case LevelType::kEvent:
      return "Event";
    case LevelType::kRest:
      return "Campfire";
    case LevelType::kEntertainment:
      return "Dice Game";
    case LevelType::kCombat:
    case LevelType::kShop:
      break;
  }
  return "";
}

std::string StoryOf(const Level& level) {
  switch (level.GetType()) {
    case LevelType::kEvent: {
      const Event& event = static_cast<const Event&>(level);
      return event.GetChoices().empty()
                 ? event.GetDescription() + " You make your choice."
                 : event.GetDescription();
    }
    case LevelType::kRest:
      return "You rest by the campfire and recover up to " +
             std::to_string(static_cast<const Rest&>(level).GetHealAmount()) +
             " HP.";
    case LevelType::kEntertainment: {
      const Entertainment& game = static_cast<const Entertainment&>(level);
      if (game.GetLastRoll() == 0) {
        return "The dice game costs " + std::to_string(game.GetCoinCost()) +
               " gold. You cannot pay, so you walk on.";
      }
      return "You pay " + std::to_string(game.GetCoinCost()) +
             " gold and roll a " + std::to_string(game.GetLastRoll()) + ".";
    }
    case LevelType::kCombat:
    case LevelType::kShop:
      break;
  }
  return "";
}

// Whether a dice roll won and how much gold it gained or lost. Empty for
// other levels and when the player could not pay.
ftxui::Element DiceResultOf(const Level& level) {
  if (level.GetType() != LevelType::kEntertainment) {
    return ftxui::emptyElement();
  }
  const Entertainment& game = static_cast<const Entertainment&>(level);
  if (game.GetLastRoll() == 0) {
    return ftxui::emptyElement();
  }
  if (game.GetReward() > 0) {
    return ftxui::text("You win! You gain " +
                       std::to_string(game.GetReward()) + " gold.") |
           ftxui::bold | ftxui::color(ftxui::Color::Green) | ftxui::center;
  }
  return ftxui::text("You lose! You lose " +
                     std::to_string(game.GetCoinCost()) + " gold.") |
         ftxui::bold | ftxui::color(ftxui::Color::Red) | ftxui::center;
}

}  // namespace

ftxui::Component MakeNodeEventScreen(const Player& player, const Level& level,
                                     int floor,
                                     NodeEventScreenActions actions) {
  auto choose = [on_choose = std::move(actions.on_choose)](int index) {
    if (on_choose) {
      on_choose(index);
    }
  };
  auto leave = [on_leave = std::move(actions.on_leave)] {
    if (on_leave) {
      on_leave();
    }
  };

  // Before a choice is made the player may still walk away.
  ftxui::Component leave_button = DrawnButton(
      [&level](bool focused) {
        return ftxui::text(ChoicesOf(level).empty() ? " Continue "
                                                    : " Leave ") |
               ftxui::border | (focused ? ftxui::inverted : ftxui::nothing);
      },
      leave);

  ftxui::Components choice_buttons;
  for (int index = 0; index < kMaxChoices; ++index) {
    ftxui::Component button = DrawnButton(
        [&level, index](bool focused) {
          return ftxui::text(" " + std::to_string(index + 1) + ". " +
                             ChoicesOf(level)[index] + " ") |
                 ftxui::border | (focused ? ftxui::inverted : ftxui::nothing);
        },
        [choose, index] { choose(index); });
    choice_buttons.push_back(ftxui::Maybe(button, [&level, index] {
      return index < static_cast<int>(ChoicesOf(level).size());
    }));
  }
  ftxui::Component choices = ftxui::Container::Vertical(choice_buttons);
  ftxui::Component layout = ftxui::Container::Vertical({choices, leave_button});

  ftxui::Component screen = ftxui::Renderer(layout, [=, &player, &level] {
    // A choice hides the choices, so the focus moves on to Continue.
    if (ChoicesOf(level).empty() && choices->Active()) {
      leave_button->TakeFocus();
    }
    return ftxui::vbox({
        RenderStatusBar(player, TitleOf(level),
                        "Floor " + std::to_string(floor)),
        ftxui::separator(),
        ftxui::text(TitleOf(level)) | ftxui::bold |
            ftxui::color(ftxui::Color::Magenta) | ftxui::center,
        ftxui::text(StoryOf(level)) | ftxui::center,
        DiceResultOf(level),
        choices->Render() | ftxui::center,
        leave_button->Render() | ftxui::center,
        RenderKeyHints({{"Up/Down", "choose"}, {"Enter", "confirm"}}),
    });
  });

  return ftxui::CatchEvent(screen, [=, &level](const ftxui::Event& event) {
    if (event.is_character() && event.character().size() == 1) {
      const int number = event.character()[0] - '0';
      if (number >= 1 && number <= static_cast<int>(ChoicesOf(level).size())) {
        choose(number - 1);
        return true;
      }
    }
    return false;
  });
}
