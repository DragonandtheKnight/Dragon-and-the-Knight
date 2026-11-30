#include "ui/new_game_screen.h"

#include <functional>
#include <string>
#include <utility>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ui/widgets.h"

namespace {

std::string NameOf(Difficulty difficulty) {
  switch (difficulty) {
    case Difficulty::kSimple:
      return "Simple";
    case Difficulty::kNormal:
      return "Normal";
    case Difficulty::kHard:
      return "Hard";
  }
  return "";
}

}  // namespace

ftxui::Component MakeNewGameScreen(Difficulty difficulty,
                                   NewGameScreenActions actions) {
  auto back = [on_back = std::move(actions.on_back)] {
    if (on_back) {
      on_back();
    }
  };
  ftxui::Component start_button =
      ActionButton("Start", std::move(actions.on_start));
  ftxui::Component back_button = ActionButton("Back", back);
  ftxui::Component buttons =
      ftxui::Container::Horizontal({start_button, back_button});

  ftxui::Component screen = ftxui::Renderer(buttons, [=] {
    return ftxui::vbox({
               ftxui::text("New Game") | ftxui::bold | ftxui::center,
               ftxui::separator(),
               ftxui::text("Difficulty: " + NameOf(difficulty)),
               ftxui::text("Change it in Settings.") | ftxui::dim,
               ftxui::text("Cross three floors and defeat the dragon at the "
                           "end of each."),
               ftxui::separator(),
               buttons->Render() | ftxui::center,
               RenderKeyHints({{"Left/Right", "choose"},
                               {"Enter", "confirm"},
                               {"Esc", "back"}}),
           }) |
           ftxui::border;
  });
  return ftxui::CatchEvent(screen, [back](const ftxui::Event& event) {
    if (event == ftxui::Event::Escape) {
      back();
      return true;
    }
    return false;
  });
}
