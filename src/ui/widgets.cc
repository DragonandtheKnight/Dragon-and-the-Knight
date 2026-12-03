#include "ui/widgets.h"

#include <algorithm>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "card/card.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/component_options.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/color.hpp"
#include "ftxui/screen/string.hpp"
#include "player/player.h"

namespace {

constexpr int kCardWidth = 15;
constexpr int kOfferWidth = 19;
constexpr int kCardHeight = 9;
constexpr int kBattleCardHeight = 7;

ftxui::Color ColorOf(CardType type) {
  switch (type) {
    case CardType::kAttack:
      return ftxui::Color::Red;
    case CardType::kDefense:
      return ftxui::Color::Blue;
    case CardType::kHeal:
      return ftxui::Color::Green;
    case CardType::kSpecial:
      return ftxui::Color::Magenta;
  }
  return ftxui::Color::Default;
}

struct RarityStyle {
  std::string name;
  ftxui::Color color;
};

RarityStyle StyleOf(CardRarity rarity) {
  switch (rarity) {
    case CardRarity::kCommon:
      return {"Common", ftxui::Color::GrayLight};
    case CardRarity::kRare:
      return {"Rare", ftxui::Color::Cyan};
    case CardRarity::kVeryRare:
      return {"Very Rare", ftxui::Color::Magenta};
    case CardRarity::kEpic:
      return {"Epic", ftxui::Color::Gold1};
  }
  return {"", ftxui::Color::Default};
}

// A window whose border alone takes border_color. window() | color() would
// also tint the text inside, and borderStyled() would tint the title. So the
// colored border is drawn first and the title and content on top of it, one
// cell in from the edges.
ftxui::Element ColoredWindow(ftxui::Element title, ftxui::Element content,
                             ftxui::BorderStyle style,
                             ftxui::Color border_color) {
  auto gap = [](ftxui::WidthOrHeight direction) {
    return ftxui::emptyElement() | ftxui::size(direction, ftxui::EQUAL, 1);
  };
  return ftxui::dbox({
      ftxui::emptyElement() | ftxui::borderStyled(style, border_color),
      // Without a separate row the title inherits the overlay's full height,
      // so a foreground color can be applied below the title glyphs.
      ftxui::vbox({ftxui::hbox({gap(ftxui::WIDTH), std::move(title)}),
                   ftxui::filler()}),
      ftxui::vbox({
          gap(ftxui::HEIGHT),
          ftxui::hbox({gap(ftxui::WIDTH), std::move(content) | ftxui::flex,
                       gap(ftxui::WIDTH)}) |
              ftxui::flex,
          gap(ftxui::HEIGHT),
      }),
  });
}

}  // namespace

std::string EnemyDisplayName(EnemyType type) {
  switch (type) {
    case EnemyType::kEmpty:
      return "";
    case EnemyType::kGiantBaby:
      return "Giant Baby";
    case EnemyType::kGiant:
      return "Giant";
    case EnemyType::kGiantKing:
      return "Giant King";
    case EnemyType::kSlime:
      return "Slime";
    case EnemyType::kSlimeHuge:
      return "Huge Slime";
    case EnemyType::kSlimeKing:
      return "Slime King";
    case EnemyType::kGoblin:
      return "Goblin";
    case EnemyType::kGoblinCaptain:
      return "Goblin Captain";
    case EnemyType::kGoblinKing:
      return "Goblin King";
    case EnemyType::kShaman:
      return "Shaman";
    case EnemyType::kShamanLeader:
      return "Shaman Leader";
    case EnemyType::kShamanKing:
      return "Shaman King";
    case EnemyType::kDragonBaby:
      return "Baby Dragon";
    case EnemyType::kDragonAdult:
      return "Dragon";
    case EnemyType::kDragonKing:
      return "Dragon King";
  }
  return "";
}

ftxui::Element RenderStatusBar(const Player& player,
                               const std::string& location,
                               const std::string& progress) {
  return ftxui::hbox({
      ftxui::text(" " + player.GetName() + " ") | ftxui::bold | ftxui::inverted,
      ftxui::text("  HP " + std::to_string(player.GetHp()) + "/" +
                  std::to_string(player.GetMaxHp())) |
          ftxui::color(ftxui::Color::Green),
      ftxui::text("  Shield " + std::to_string(player.GetShield())) |
          ftxui::color(ftxui::Color::Blue),
      ftxui::text("  Gold " + std::to_string(player.GetGold())) |
          ftxui::color(ftxui::Color::Yellow),
      ftxui::filler(),
      ftxui::text(location) | ftxui::bold,
      ftxui::text("  " + progress + " "),
  });
}

ftxui::Element RenderCard(const Card& card, int number, bool selected,
                         CardLayout layout, int player_heal_percent) {
  // Keep five cards side by side in battle. Offer screens have up to four.
  const int width = layout == CardLayout::kOffers ? kOfferWidth : kCardWidth;
  const int height =
      layout == CardLayout::kBattle ? kBattleCardHeight : kCardHeight;
  // The cost sits in the border so the name gets the whole first line. A free
  // card shows one hollow dot, so every card shows its cost.
  const int cost = card.GetCost();
  ftxui::Element title = ftxui::hbox({
      ftxui::text(number > 0 ? " " + std::to_string(number) + " " : " "),
      RenderApDots(cost, cost > 0 ? cost : 1),
      ftxui::text(" "),
  });
  const RarityStyle rarity = StyleOf(card.GetRarity());
  const std::string name = card.GetName();
  ftxui::Element title_text = ftxui::string_width(name) <= width - 2
                                 ? ftxui::text(name)
                                 : ftxui::paragraph(name);
  ftxui::Element body = ftxui::vbox({
      std::move(title_text) | ftxui::bold |
          ftxui::color(ColorOf(card.GetType())),
      // Only the description is flexible. The frame keeps any overflow
      // out of the fixed rarity row.
      ftxui::paragraph(card.GetDescription(player_heal_percent)) |
          ftxui::yframe | ftxui::yflex,
      ftxui::text(rarity.name) | ftxui::color(rarity.color),
  });
  return ColoredWindow(std::move(title), std::move(body),
                       selected ? ftxui::DOUBLE : ftxui::ROUNDED,
                       selected ? ftxui::Color::Yellow : rarity.color) |
         ftxui::size(ftxui::WIDTH, ftxui::EQUAL, width) |
         ftxui::size(ftxui::HEIGHT, ftxui::EQUAL, height);
}

ftxui::Element RenderOfferTile(const std::string& name,
                               const std::string& description,
                               const std::string& label, int number,
                               bool selected) {
  ftxui::Element body = ftxui::vbox({
      ftxui::text(name) | ftxui::bold | ftxui::color(ftxui::Color::Green),
      ftxui::paragraph(description) | ftxui::yframe | ftxui::yflex,
      ftxui::text(label) | ftxui::color(ftxui::Color::Green),
  });
  return ColoredWindow(ftxui::text(" " + std::to_string(number) + " "),
                       std::move(body),
                       selected ? ftxui::DOUBLE : ftxui::ROUNDED,
                       selected ? ftxui::Color::Yellow : ftxui::Color::Green) |
         ftxui::size(ftxui::WIDTH, ftxui::EQUAL, kOfferWidth) |
         ftxui::size(ftxui::HEIGHT, ftxui::EQUAL, kCardHeight);
}

ftxui::Element RenderApDots(int filled, int total) {
  ftxui::Elements dots;
  for (int i = 0; i < std::max(filled, total); ++i) {
    dots.push_back(i < filled ? ftxui::text("\u25CF") |
                                    ftxui::color(ftxui::Color::Orange1)
                              : ftxui::text("\u25CB") | ftxui::dim);
  }
  return ftxui::hbox(std::move(dots));
}

ftxui::Element RenderKeyHints(const std::vector<KeyHint>& hints) {
  ftxui::Elements parts;
  for (const KeyHint& hint : hints) {
    if (!parts.empty()) {
      parts.push_back(ftxui::text("    "));
    }
    parts.push_back(ftxui::text(hint.keys) | ftxui::bold);
    parts.push_back(ftxui::text(" " + hint.action) | ftxui::dim);
  }
  return ftxui::hbox(std::move(parts));
}

namespace {

std::function<void()> SafeCall(std::function<void()> action) {
  return [action = std::move(action)] {
    if (action) {
      action();
    }
  };
}

}  // namespace

ftxui::Component ActionButton(const std::string& label,
                              std::function<void()> on_click) {
  return ftxui::Button(label, SafeCall(std::move(on_click)),
                       ftxui::ButtonOption::Border());
}

ftxui::Component DrawnButton(std::function<ftxui::Element(bool focused)> draw,
                             std::function<void()> on_click) {
  ftxui::ButtonOption option;
  option.on_click = SafeCall(std::move(on_click));
  option.transform = [draw = std::move(draw)](const ftxui::EntryState& state) {
    return draw(state.focused);
  };
  return ftxui::Button(std::move(option));
}
