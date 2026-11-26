#include "ui/load_game_screen.h"

#include <functional>
#include <utility>

#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ui/widgets.h"

ftxui::Component MakeLoadGameScreen(std::function<void()> on_back) {
  auto back = [on_back = std::move(on_back)] {
    if (on_back) {
      on_back();
    }
  };
  ftxui::Component back_button = ActionButton("Back", back);
  ftxui::Component screen = ftxui::Renderer(back_button, [=] {
    return ftxui::vbox({
               ftxui::text("Load Game") | ftxui::bold | ftxui::center,
               ftxui::separator(),
               ftxui::text("No saved run."),
               ftxui::text("Runs are not saved yet.") | ftxui::dim,
               ftxui::separator(),
               back_button->Render() | ftxui::center,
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
