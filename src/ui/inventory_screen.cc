#include "ui/inventory_screen.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "card/card.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "player/player.h"
#include "ui/widgets.h"

namespace {

constexpr int kCardsPerRow = 4;

}  // namespace

ftxui::Component MakeInventoryScreen(const Player& player,
                                     std::function<void()> on_back,
                                     int player_heal_percent) {
  auto back = [on_back = std::move(on_back)] {
    if (on_back) {
      on_back();
    }
  };
  ftxui::Component back_button = ActionButton("Back", back);

  ftxui::Component screen = ftxui::Renderer(back_button, [=, &player] {
    const std::vector<Card>& cards = player.GetDeck().GetCards();
    ftxui::Elements rows;
    for (int start = 0; start < static_cast<int>(cards.size());
         start += kCardsPerRow) {
      ftxui::Elements row;
      for (int index = start; index < start + kCardsPerRow &&
                              index < static_cast<int>(cards.size());
           ++index) {
        row.push_back(RenderCard(cards[index], index + 1, false,
                                 CardLayout::kStandard, player_heal_percent));
      }
      rows.push_back(ftxui::hbox(std::move(row)));
    }
    return ftxui::vbox({
        RenderStatusBar(player, "Backpack", ""),
        ftxui::separator(),
        ftxui::text("Max HP " + std::to_string(player.GetMaxHp()) +
                    "   Max AP " + std::to_string(player.GetMaxEnergy()) +
                    "   Gold gained this run " +
                    std::to_string(player.GetTotalGoldGained())),
        ftxui::text("Deck (" + std::to_string(cards.size()) +
                    " cards, view only)") |
            ftxui::bold,
        ftxui::vbox(std::move(rows)) | ftxui::center,
        back_button->Render() | ftxui::center,
        RenderKeyHints({{"Esc", "back"}, {"b", "back"}}),
    });
  });

  return ftxui::CatchEvent(screen, [back](const ftxui::Event& event) {
    if (event == ftxui::Event::Escape ||
        event == ftxui::Event::Character('b')) {
      back();
      return true;
    }
    return false;
  });
}
