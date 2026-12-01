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

// A boss drops five; slots past the last card are hidden.
constexpr int kMaxChoices = 5;
// Three offer cards fill an 80 column terminal.
constexpr int kCardsPerRow = 3;

std::string RecoveryLabel(const LootOffer& offer) {
  const std::string amount = std::to_string(offer.recovery_amount);
  return offer.recovery_raises_max_hp ? " +" + amount + " Max HP "
                                      : " Heal " + amount + " HP ";
}

std::string Prompt(const std::vector<Card>& cards, const LootOffer& offer) {
  if (cards.empty() && !offer.recovery) {
    return "Your deck is settled.";
  }
  if (offer.recovery) {
    return "Take one card or the recovery, or skip.";
  }
  if (offer.picks_left > 1) {
    return "Take up to " + std::to_string(offer.picks_left) +
           " cards into your deck, or skip.";
  }
  return "Take one card into your deck, or skip.";
}

}  // namespace

ftxui::Component MakeLootScreen(int gold_reward,
                                const std::vector<Card>& card_choices,
                                const LootOffer& offer,
                                LootScreenActions actions) {
  auto take = [on_take = std::move(actions.on_take_card)](int index) {
    if (on_take) {
      on_take(index);
    }
  };
  auto recover = [on_recover = std::move(actions.on_take_recovery)] {
    if (on_recover) {
      on_recover();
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

  ftxui::Components rows;
  for (int first = 0; first < kMaxChoices; first += kCardsPerRow) {
    ftxui::Components row;
    for (int index = first;
         index < first + kCardsPerRow && index < kMaxChoices; ++index) {
      ftxui::Component button = DrawnButton(
          [&card_choices, index](bool focused) {
            return RenderCard(card_choices[index], index + 1, focused,
                              CardLayout::kOffers);
          },
          [take, index] { take(index); });
      row.push_back(ftxui::Maybe(button, [&card_choices, index] {
        return index < static_cast<int>(card_choices.size());
      }));
    }
    rows.push_back(ftxui::Container::Horizontal(row));
  }
  ftxui::Component cards = ftxui::Container::Vertical(rows);

  ftxui::Component recovery_button = ftxui::Maybe(
      DrawnButton(
          [&offer](bool focused) {
            return ftxui::text(RecoveryLabel(offer)) | ftxui::border |
                   ftxui::color(ftxui::Color::Green) |
                   (focused ? ftxui::inverted : ftxui::nothing);
          },
          recover),
      [&offer] { return offer.recovery; });
  // Once the loot is taken, the same button moves on.
  ftxui::Component skip_button = DrawnButton(
      [&card_choices, &offer](bool focused) {
        const bool done = card_choices.empty() && !offer.recovery;
        return ftxui::text(done ? " Continue " : " Skip ") | ftxui::border |
               (focused ? ftxui::inverted : ftxui::nothing);
      },
      skip);
  ftxui::Component backpack = ActionButton("Backpack", open_backpack);
  ftxui::Component buttons =
      ftxui::Container::Horizontal({recovery_button, skip_button, backpack});
  ftxui::Component layout = ftxui::Container::Vertical({cards, buttons});

  ftxui::Component screen =
      ftxui::Renderer(layout, [=, &card_choices, &offer] {
        // Once the loot is taken only Continue is left to press.
        if (card_choices.empty() && !offer.recovery &&
            (cards->Active() || recovery_button->Focused())) {
          skip_button->TakeFocus();
        }
        ftxui::Elements card_rows;
        for (const ftxui::Component& row : rows) {
          card_rows.push_back(row->Render() | ftxui::center);
        }
        ftxui::Elements button_row;
        if (offer.recovery) {
          button_row.push_back(recovery_button->Render());
          button_row.push_back(ftxui::text(" "));
        }
        button_row.push_back(skip_button->Render());
        button_row.push_back(ftxui::text(" "));
        button_row.push_back(backpack->Render());
        std::vector<KeyHint> hints = {{"Arrows", "choose"}, {"Enter", "take"}};
        if (offer.recovery) {
          hints.push_back({"r", "recover"});
        }
        hints.push_back({"s", "skip"});
        hints.push_back({"b", "backpack"});
        return ftxui::vbox({
                   ftxui::text("Victory!") | ftxui::bold |
                       ftxui::color(ftxui::Color::Green) | ftxui::center,
                   ftxui::text("You gain " + std::to_string(gold_reward) +
                               " gold.") |
                       ftxui::color(ftxui::Color::Yellow) | ftxui::center,
                   ftxui::separator(),
                   ftxui::text(Prompt(card_choices, offer)) | ftxui::center,
                   ftxui::vbox(std::move(card_rows)),
                   ftxui::hbox(std::move(button_row)) | ftxui::center,
                   RenderKeyHints(hints) | ftxui::center,
               }) |
               ftxui::border;
      });

  return ftxui::CatchEvent(screen, [=, &offer](const ftxui::Event& event) {
    if (event == ftxui::Event::Character('r') && offer.recovery) {
      recover();
      return true;
    }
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
