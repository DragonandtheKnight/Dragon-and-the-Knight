#include "ui/exchange_card_screen.h"

#include <functional>
#include <utility>
#include <vector>

#include "card/card.h"
#include "card/deck.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/color.hpp"
#include "ui/widgets.h"

namespace {

constexpr int kCardsPerRow = 4;

}  // namespace

ftxui::Component MakeExchangeCardScreen(const Card& card_to_add,
                                        const Deck& deck,
                                        ExchangeCardScreenActions actions,
                                        int player_heal_percent) {
  auto exchange = [on_exchange = std::move(actions.on_exchange)](int index) {
    if (on_exchange) {
      on_exchange(index);
    }
  };
  auto cancel = [on_cancel = std::move(actions.on_cancel)] {
    if (on_cancel) {
      on_cancel();
    }
  };

  const std::vector<Card>& cards = deck.GetCards();
  ftxui::Components rows;
  for (int start = 0; start < static_cast<int>(cards.size());
       start += kCardsPerRow) {
    ftxui::Components row;
    for (int index = start;
         index < start + kCardsPerRow && index < static_cast<int>(cards.size());
         ++index) {
      row.push_back(DrawnButton(
          [&deck, index, player_heal_percent](bool focused) {
            return RenderCard(deck.GetCards()[index], index + 1, focused,
                              CardLayout::kStandard, player_heal_percent);
          },
          [exchange, index] { exchange(index); }));
    }
    rows.push_back(ftxui::Container::Horizontal(std::move(row)));
  }
  ftxui::Component grid = ftxui::Container::Vertical(rows);
  ftxui::Component cancel_button = ActionButton("Cancel", cancel);
  ftxui::Component layout = ftxui::Container::Vertical({grid, cancel_button});

  ftxui::Component screen = ftxui::Renderer(layout, [=, &card_to_add] {
    ftxui::Elements grid_rows;
    for (const ftxui::Component& row : rows) {
      grid_rows.push_back(row->Render());
    }
    return ftxui::vbox({
        ftxui::text("Exchange a Card") | ftxui::bold | ftxui::center,
        ftxui::separator(),
        ftxui::hbox({
            ftxui::vbox({
                ftxui::text("New card") | ftxui::bold,
                RenderCard(card_to_add, 0, true, CardLayout::kStandard,
                           player_heal_percent),
                ftxui::paragraph("Your deck holds " +
                                 std::to_string(cards.size()) +
                                 " cards. Pick the one it replaces.") |
                    ftxui::size(ftxui::WIDTH, ftxui::EQUAL, 15),
            }),
            ftxui::text(" "),
            ftxui::vbox(std::move(grid_rows)),
        }) | ftxui::center,
        cancel_button->Render() | ftxui::center,
        RenderKeyHints(
            {{"Arrows", "choose"}, {"Enter", "replace"}, {"Esc", "cancel"}}) |
            ftxui::center,
    });
  });

  return ftxui::CatchEvent(screen, [cancel](const ftxui::Event& event) {
    if (event == ftxui::Event::Escape) {
      cancel();
      return true;
    }
    return false;
  });
}
