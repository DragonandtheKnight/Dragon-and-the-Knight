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
    "The young dragon falls, its last breath fading into smoke. Beyond its "
    "nest, a narrow passage leads further into the ruins. You stop to catch "
    "your breath, but a deeper roar echoes through the stone. Something "
    "larger is waiting ahead.",
    "The adult dragon crashes to the ground, its wings stretched across the "
    "broken stone. You wait until the dust settles before stepping past it. "
    "Ahead stands the entrance to the Dragon King's lair. This time, nothing "
    "comes out to meet you. You will have to go in.",
    "The Dragon King's final roar fades, and the chamber falls silent. You "
    "keep your shield raised for a moment, waiting for another attack. None "
    "comes. With the last dragon defeated, you finally lower your sword and "
    "turn toward the long road home.",
};

std::string_view StoryForFloor(int floor) {
  if (floor < 1 || static_cast<std::size_t>(floor) > kFloorStories.size()) {
    return "[Floor-clear story goes here.]";
  }
  return kFloorStories[floor - 1];
}

}  // namespace

ftxui::Component MakeFloorTransitionScreen(int cleared_floor, bool final_floor,
                                           std::function<void()> on_continue,
                                           int heal_percent) {
  const std::string healed =
      heal_percent >= 100
          ? "HP fully restored."
          : std::to_string(heal_percent) + "% of missing HP restored.";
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
               ftxui::paragraphAlignCenter(StoryForFloor(cleared_floor)) |
                   ftxui::dim,
               ftxui::text(healed) |
                   ftxui::color(ftxui::Color::Green) | ftxui::center,
               continue_button->Render() | ftxui::center,
           }) |
           ftxui::border;
  });
}
