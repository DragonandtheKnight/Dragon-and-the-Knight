#include "ui/loot_screen.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "card/card.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/color.hpp"
#include "ui/widgets.h"

namespace {

// More than any battle drops; slots past the last card are hidden.
constexpr int kMaxChoices = 4;

}  // namespace

ftxui::Component MakeLootScreen(int gold_reward,
                                const std::vector<Card>& card_choices,
                                LootScreenActions actions) {
  auto take = [on_take = std::move(actions.on_take_card)](int index) {
    if (on_take) {
      on_take(index);
    }
  };
  auto skip = [on_skip = std::move(actions.on_skip)] {
    if (on_skip) {
      on_skip();
    }
  };
  auto open_backpack = [on_open = std::move(actions.on_open_backpack)] {
    if (on_open) {
      on_open();
    }
  };

  ftxui::Components card_buttons;
  for (int index = 0; index < kMaxChoices; ++index) {
    ftxui::Component button = DrawnButton(
        [&card_choices, index](bool focused) {
          return RenderCard(card_choices[index], index + 1, focused,
                            CardLayout::kOffers);
        },
        [take, index] { take(index); });
    card_buttons.push_back(ftxui::Maybe(button, [&card_choices, index] {
      return index < static_cast<int>(card_choices.size());
    }));
  }
  ftxui::Component card_row = ftxui::Container::Horizontal(card_buttons);
  // Once a card is taken the choices are gone, and the same button moves on.
  ftxui::Component skip_button = DrawnButton(
      [&card_choices](bool focused) {
        return ftxui::text(card_choices.empty() ? " Continue " : " Skip ") |
               ftxui::border | (focused ? ftxui::inverted : ftxui::nothing);
      },
      skip);
  ftxui::Component backpack = ActionButton("Backpack", open_backpack);
  ftxui::Component layout = ftxui::Container::Vertical(
      {card_row, ftxui::Container::Horizontal({skip_button, backpack})});

  ftxui::Component screen = ftxui::Renderer(layout, [=, &card_choices] {
    // Once the card is taken only Continue is left to press.
    if (card_choices.empty() && card_row->Active()) {
      skip_button->TakeFocus();
    }
    return ftxui::vbox({
               ftxui::text("Victory!") | ftxui::bold |
                   ftxui::color(ftxui::Color::Green) | ftxui::center,
               ftxui::text("You gain " + std::to_string(gold_reward) +
                           " gold.") |
                   ftxui::color(ftxui::Color::Yellow) | ftxui::center,
               ftxui::separator(),
               ftxui::text(card_choices.empty()
                               ? "Your deck is settled."
                               : "Take one card into your deck, or skip.") |
                   ftxui::center,
               card_row->Render() | ftxui::center,
               ftxui::hbox({skip_button->Render(), ftxui::text(" "),
                            backpack->Render()}) |
                   ftxui::center,
               RenderKeyHints({{"Arrows", "choose"},
                               {"Enter", "take"},
                               {"s", "skip"},
                               {"b", "backpack"}}) |
                   ftxui::center,
           }) |
           ftxui::border;
  });

  return ftxui::CatchEvent(screen, [=](const ftxui::Event& event) {
    if (event == ftxui::Event::Character('s')) {
      skip();
      return true;
    }
    if (event == ftxui::Event::Character('b')) {
      open_backpack();
      return true;
    }
    return false;
  });
}
