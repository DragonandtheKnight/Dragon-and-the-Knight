#include "ui/shop_screen.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "card/card.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/color.hpp"
#include "game/game.h"
#include "level/shop.h"
#include "player/player.h"
#include "ui/widgets.h"

ftxui::Component MakeShopScreen(const Player& player, const Shop& shop,
                                int floor, ShopScreenActions actions,
                                int player_heal_percent) {
  auto buy = [on_buy = std::move(actions.on_buy_card)](int index) {
    if (on_buy) {
      on_buy(index);
    }
  };
  auto buy_heal = [on_heal = std::move(actions.on_buy_heal)] {
    if (on_heal) {
      on_heal();
    }
  };
  auto leave = [on_leave = std::move(actions.on_leave)] {
    if (on_leave) {
      on_leave();
    }
  };
  auto open_backpack = [on_open = std::move(actions.on_open_backpack)] {
    if (on_open) {
      on_open();
    }
  };

  ftxui::Components offers;
  for (int index = 0; index < static_cast<int>(shop.GetCards().size());
       ++index) {
    offers.push_back(DrawnButton(
        [&player, &shop, index, player_heal_percent](bool focused) {
          const int price = shop.GetPrices()[index];
          const bool available = shop.IsOfferAvailable(index);
          const bool affordable = available && player.GetGold() >= price;
          ftxui::Element offer = ftxui::vbox({
              RenderCard(shop.GetCards()[index], index + 1,
                         available && focused, CardLayout::kOffers,
                         player_heal_percent),
              ftxui::text(available ? std::to_string(price) + " gold"
                                    : "Sold out") |
                  ftxui::hcenter |
                  ftxui::color(affordable ? ftxui::Color::Yellow
                                          : ftxui::Color::GrayDark),
          });
          return affordable ? offer : offer | ftxui::dim;
        },
        [&shop, buy, index] {
          if (shop.IsOfferAvailable(index)) {
            buy(index);
          }
        }));
  }
  ftxui::Component offer_row = ftxui::Container::Horizontal(offers);
  ftxui::Component heal_button =
      ActionButton("Heal " + std::to_string(Game::kHealAmount) + " HP (" +
                       std::to_string(Game::kHealPrice) + " gold)",
                   buy_heal);
  ftxui::Component leave_button = ActionButton("Leave", leave);
  ftxui::Component backpack = ActionButton("Backpack", open_backpack);
  ftxui::Component button_row =
      ftxui::Container::Horizontal({heal_button, leave_button, backpack});
  ftxui::Component layout = ftxui::Container::Vertical({offer_row, button_row});

  const bool has_offers = !offers.empty();
  ftxui::Component screen = ftxui::Renderer(layout, [=, &player] {
    return ftxui::vbox({
        RenderStatusBar(player, "Shop", "Floor " + std::to_string(floor)),
        ftxui::separator(),
        ftxui::text(has_offers
                        ? "A bought card replaces one in your deck."
                        : "No cards for sale.") |
            ftxui::center,
        has_offers
            ? ftxui::text("Gold is spent when you confirm the exchange.") |
                  ftxui::dim | ftxui::center
            : ftxui::emptyElement(),
        offer_row->Render() | ftxui::center,
        button_row->Render() | ftxui::center,
        RenderKeyHints({{"Arrows", "choose"},
                        {"Enter", "buy"},
                        {"b", "backpack"},
                        {"Esc", "leave"}}),
    });
  });

  return ftxui::CatchEvent(screen, [=](const ftxui::Event& event) {
    if (event == ftxui::Event::Escape) {
      leave();
      return true;
    }
    if (event == ftxui::Event::Character('b')) {
      open_backpack();
      return true;
    }
    return false;
  });
}
