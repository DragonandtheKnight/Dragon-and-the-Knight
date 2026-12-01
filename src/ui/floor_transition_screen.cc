#include "ui/floor_transition_screen.h"

#include <array>
#include <cstddef>
#include <functional>
#include <string>
#include <string_view>
#include <utility>

#include "ftxui/component/component.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/color.hpp"
#include "ui/widgets.h"

namespace {

constexpr std::array<std::string_view, 3> kFloorStories = {
    "[Floor 1 story goes here.]",
    "[Floor 2 story goes here.]",
    "[Floor 3 story goes here.]",
};

std::string_view StoryForFloor(int floor) {
  if (floor < 1 || static_cast<std::size_t>(floor) > kFloorStories.size()) {
    return "[Floor-clear story goes here.]";
  }
  return kFloorStories[floor - 1];
}

}  // namespace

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
               ftxui::text(StoryForFloor(cleared_floor)) |
                   ftxui::dim | ftxui::center,
               ftxui::text("HP fully restored.") |
                   ftxui::color(ftxui::Color::Green) | ftxui::center,
               continue_button->Render() | ftxui::center,
           }) |
           ftxui::border;
  });
}
