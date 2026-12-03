#pragma once

#include <functional>
#include <string>
#include <vector>

#include "enemy/enemy_type.h"
#include "ftxui/component/component_base.hpp"
#include "ftxui/dom/elements.hpp"

class Card;
class Player;

std::string EnemyDisplayName(EnemyType type);

struct KeyHint {
  std::string keys;
  std::string action;
};

ftxui::Element RenderStatusBar(const Player& player,
                               const std::string& location,
                               const std::string& progress);

enum class CardLayout { kStandard, kBattle, kOffers };

// The cost is drawn as AP dots in the border and the rarity on the last line.
ftxui::Element RenderCard(const Card& card, int number, bool selected,
                         CardLayout layout = CardLayout::kStandard,
                         int player_heal_percent = 100);

// An offer shaped like an offer card that is not a card, such as a battle's
// recovery. label takes the place of the rarity.
ftxui::Element RenderOfferTile(const std::string& name,
                               const std::string& description,
                               const std::string& label, int number,
                               bool selected);

// A filled dot for each of filled action points, then a hollow dot for each
// point up to total.
ftxui::Element RenderApDots(int filled, int total);

ftxui::Element RenderKeyHints(const std::vector<KeyHint>& hints);

// A bordered button with a fixed label. An empty on_click does nothing.
ftxui::Component ActionButton(const std::string& label,
                              std::function<void()> on_click);

// A button drawn by draw, which gets whether the button is focused or under
// the mouse. Enter or a click runs on_click; an empty on_click does nothing.
ftxui::Component DrawnButton(std::function<ftxui::Element(bool focused)> draw,
                             std::function<void()> on_click);
