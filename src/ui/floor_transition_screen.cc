#include "ui/floor_transition_screen.h"

#include <functional>
#include <string>
#include <utility>

#include "ftxui/component/component.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/color.hpp"
#include "ui/widgets.h"

ftxui::Component MakeFloorTransitionScreen(int cleared_floor, bool final_floor,
                                           std::function<void()> on_continue) {
  ftxui::Component continue_button =
      ActionButton("Continue", std::move(on_continue));
  return ftxui::Renderer(continue_button, [=] {
    return ftxui::vbox({
               ftxui::text("Floor " + std::to_string(cleared_floor) +
                           " Cleared") |
                   ftxui::bold | ftxui::color(ftxui::Color::Green) |
                   ftxui::center,
               ftxui::separator(),
               ftxui::text(final_floor
                               ? "The last dragon falls. Your journey ends."
                               : "Stairs lead down to floor " +
                                     std::to_string(cleared_floor + 1) +
                                     ". The enemies grow stronger.") |
                   ftxui::center,
               continue_button->Render() | ftxui::center,
           }) |
           ftxui::border;
  });
}
