#include "ui/battle_screen.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "card/card.h"
#include "card/card_type.h"
#include "card/deck.h"
#include "card/effect_context.h"
#include "card/target_type.h"
#include "combat/buff.h"
#include "combat/combat.h"
#include "combat/enemy_skill_cards.h"
#include "enemy/enemy.h"
#include "enemy/enemy_skill.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/screen/color.hpp"
#include "ftxui/screen/string.hpp"
#include "player/player.h"
#include "ui/combat_log_view.h"
#include "ui/widgets.h"

namespace {

constexpr int kEnemyWidth = 15;
constexpr int kPlayerWidth = 18;
constexpr int kNoCard = -1;

ftxui::Element RenderEnemyName(const std::string& name) {
  // Leave one column for each side of the frame. Wrap longer names without
  // widening the panel, so four enemies still fit beside the player.
  constexpr int kNameWidth = kEnemyWidth - 2;
  auto label = ftxui::string_width(name) <= kNameWidth
                   ? ftxui::text(name)
                   : ftxui::paragraph(name);
  return label | ftxui::bold;
}

// A card that only ever acts on the player never needs an enemy picked, even
// when its type says it is an attack or a special card.
bool TargetsOnlySelf(const Card& card) {
  const std::vector<TargetType> targets = card.GetEffectTargetTypes();
  return !targets.empty() &&
         std::all_of(targets.begin(), targets.end(), [](TargetType target) {
           return target == TargetType::kSelf;
         });
}

// Attacks and special cards act on the enemy the player picks.
bool NeedsTarget(const Card& card) {
  if (TargetsOnlySelf(card)) {
    return false;
  }
  return card.GetType() == CardType::kAttack ||
         card.GetType() == CardType::kSpecial;
}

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
  return ftxui::Color::Magenta;
}

// The card the enemy will play next: its name, then what it does.
// Enemy descriptions show damage after the difficulty scales it.
std::string IntentDescription(const Card& card, const Combat& combat,
                              EnemySkill skill) {
  if (skill == EnemySkill::kGoblinDashLv3) {
    const Card& follow_up =
        *GetEnemySkillCard(EnemySkill::kGoblinDashAttackLv3);
    const int damage = ScaleByPercent(
        follow_up.GetValue(),
        combat.GetEnemyDamagePercentForRound(combat.GetRound() + 1));
    return "Gain " + std::to_string(card.GetValue()) + " shield. Next: " +
           std::to_string(damage) + " dmg.";
  }
  const std::string description = card.GetDescription();
  const std::string word = " damage";
  const std::size_t at = description.find(word);
  if (at == std::string::npos) {
    return description;
  }
  std::size_t first = at;
  while (first > 0 && std::isdigit(static_cast<unsigned char>(
                          description[first - 1])) != 0) {
    --first;
  }
  if (first == at) {
    return description;
  }
  const int damage = std::stoi(description.substr(first, at - first));
  return description.substr(0, first) +
         std::to_string(ScaleByPercent(damage,
                                       combat.GetEnemyDamagePercent())) +
         description.substr(at);
}

ftxui::Element RenderIntent(const Combat& combat, int slot) {
  const Card* card = combat.GetNextActCard(slot);
  if (card == nullptr) {
    return ftxui::text("");
  }
  return ftxui::vbox({
      ftxui::paragraph(card->GetName()) | ftxui::bold |
          ftxui::color(ColorOf(card->GetType())),
      ftxui::paragraph(IntentDescription(*card, combat,
                                          combat.GetNextAct(slot))) |
          ftxui::dim,
  });
}

ftxui::Element HpBar(int hp, int max_hp, ftxui::Color bar_color) {
  const float ratio =
      max_hp > 0 ? static_cast<float>(hp) / static_cast<float>(max_hp) : 0.0F;
  return ftxui::vbox({
      ftxui::text("HP " + std::to_string(hp) + "/" + std::to_string(max_hp)),
      ftxui::gauge(ratio) | ftxui::color(bar_color),
  });
}

// What the player is doing between key presses. It survives redraws but not
// leaving the screen, which is fine: a half-chosen card is not game state.
struct BattleState {
  int targeting_card = kNoCard;
  // The containers keep the index of the focused card and enemy here.
  int focused_card = 0;
  int focused_enemy = 0;
  // Set once the hand row exists, so choosing a target can return to it. Weak
  // because the hand row's buttons own this state.
  std::weak_ptr<ftxui::ComponentBase> hand_row;
};

}  // namespace

ftxui::Component MakeBattleScreen(const Player& player, const Combat& combat,
                                  int floor, BattleScreenActions actions) {
  auto state = std::make_shared<BattleState>();
  auto play = [on_play = std::move(actions.on_play_card)](int card, int slot) {
    if (on_play) {
      on_play(card, slot);
    }
  };
  auto end_turn = [on_end = std::move(actions.on_end_turn), state] {
    state->targeting_card = kNoCard;
    if (on_end) {
      on_end();
    }
  };
  auto open_deck = [on_open = std::move(actions.on_open_deck)] {
    if (on_open) {
      on_open();
    }
  };
  const std::vector<Card>* hand = &player.GetDeck().GetHand();

  ftxui::Components enemy_buttons;
  for (int slot = 0; slot < Combat::kMaxEnemySlots; ++slot) {
    ftxui::Component button = DrawnButton(
        [&combat, state, slot](bool focused) {
          const Enemy& enemy = *combat.GetEnemy(slot);
          const bool targeted = state->targeting_card != kNoCard && focused;
          ftxui::Element box =
              ftxui::window(
                  // Shield sits in the border to leave room for the intent.
                  ftxui::hbox({
                      ftxui::text(" " + std::to_string(slot + 1) + " "),
                      ftxui::text("Shield " +
                                  std::to_string(enemy.GetShield()) + " ") |
                          ftxui::color(ftxui::Color::Blue),
                  }),
                  ftxui::vbox({
                      RenderEnemyName(EnemyDisplayName(enemy.GetName())),
                      HpBar(enemy.GetHp(), enemy.GetMaxHp(), ftxui::Color::Red),
                      enemy.IsAlive()
                          ? RenderIntent(combat, slot)
                          : ftxui::text("Defeated") | ftxui::dim,
                  }),
                  targeted ? ftxui::DOUBLE : ftxui::ROUNDED) |
              ftxui::size(ftxui::WIDTH, ftxui::EQUAL, kEnemyWidth);
          if (targeted) {
            return box | ftxui::color(ftxui::Color::Yellow);
          }
          return enemy.IsAlive() ? box : box | ftxui::dim;
        },
        [&combat, state, play, slot] {
          const Enemy& enemy = *combat.GetEnemy(slot);
          if (state->targeting_card == kNoCard || !enemy.IsAlive()) {
            return;
          }
          const int card = state->targeting_card;
          state->targeting_card = kNoCard;
          if (ftxui::Component hand_row = state->hand_row.lock()) {
            hand_row->TakeFocus();
          }
          play(card, slot);
        });
    enemy_buttons.push_back(ftxui::Maybe(
        button, [&combat, slot] { return !combat.GetEnemy(slot)->IsEmpty(); }));
  }
  ftxui::Component enemy_row =
      ftxui::Container::Horizontal(enemy_buttons, &state->focused_enemy);

  ftxui::Components card_buttons;
  for (int index = 0; index < Combat::kHandSize; ++index) {
    ftxui::Component button = DrawnButton(
        [hand, &combat, state, index](bool focused) {
          const Card& card = (*hand)[index];
          ftxui::Element box = RenderCard(
              card, index + 1, focused || state->targeting_card == index,
              CardLayout::kBattle, combat.GetRules().player_heal_percent);
          return card.GetCost() <= combat.GetCurrentAp() ? box
                                                         : box | ftxui::dim;
        },
        [hand, &combat, state, play, index, enemy_row] {
          const Card& card = (*hand)[index];
          if (card.GetCost() > combat.GetCurrentAp()) {
            return;
          }
          if (NeedsTarget(card)) {
            state->targeting_card = index;
            for (int slot = Combat::kMaxEnemySlots - 1; slot >= 0; --slot) {
              if (combat.GetEnemy(slot)->IsAlive()) {
                state->focused_enemy = slot;
              }
            }
            enemy_row->TakeFocus();
            return;
          }
          state->targeting_card = kNoCard;
          play(index, -1);
        });
    card_buttons.push_back(ftxui::Maybe(button, [hand, index] {
      return index < static_cast<int>(hand->size());
    }));
  }
  ftxui::Component hand_row =
      ftxui::Container::Horizontal(card_buttons, &state->focused_card);
  state->hand_row = hand_row;

  ftxui::Component end_turn_button = ActionButton("End Turn", end_turn);
  ftxui::Component deck_button = ActionButton("Deck", open_deck);
  ftxui::Component button_row =
      ftxui::Container::Horizontal({end_turn_button, deck_button});
  ftxui::Component layout =
      ftxui::Container::Vertical({enemy_row, hand_row, button_row});
  hand_row->TakeFocus();
  const auto log_view = MakeCombatLogView(combat.GetLog(), [&combat](int slot) {
    return slot >= 0 && slot < Combat::kMaxEnemySlots
               ? EnemyDisplayName(combat.GetEnemy(slot)->GetName())
               : std::string();
  });

  ftxui::Component screen = ftxui::Renderer(layout, [=, &player, &combat] {
    // Playing a card shrinks the hand; keep the focus on a card that is drawn.
    const int last_card = static_cast<int>(hand->size()) - 1;
    if (state->focused_card > last_card) {
      state->focused_card = last_card < 0 ? 0 : last_card;
    }
    ftxui::Elements buffs;
    for (const BuffInfo& buff : combat.GetBuff().GetBuffs()) {
      buffs.push_back(
          ftxui::text(buff.name + " " + std::to_string(buff.remaining_rounds)) |
          ftxui::color(ftxui::Color::Magenta));
    }
    if (buffs.empty()) {
      buffs.push_back(ftxui::text("No buffs") | ftxui::dim);
    }
    ftxui::Element knight =
        ftxui::window(
            ftxui::text(" " + player.GetName() + " "),
            ftxui::vbox({
                HpBar(player.GetHp(), player.GetMaxHp(), ftxui::Color::Green),
                ftxui::text("Shield " + std::to_string(player.GetShield())) |
                    ftxui::color(ftxui::Color::Blue),
                ftxui::vbox(std::move(buffs)),
            })) |
        ftxui::size(ftxui::WIDTH, ftxui::EQUAL, kPlayerWidth);

    // While a card waits for a target, its prompt takes the key hints' line.
    ftxui::Element hints =
        state->targeting_card != kNoCard
            ? ftxui::text(
                  "Choose a target: Left/Right, then Enter. Esc "
                  "cancels.") |
                  ftxui::color(ftxui::Color::Yellow)
            : RenderKeyHints({{"Arrows", "choose"},
                              {"Enter", "play"},
                              {"e", "end turn"},
                              {"b", "deck"},
                              {"PgUp/PgDn", "log"}});
    ftxui::Element hand_view =
        hand->empty()
            ? ftxui::text("No cards left. End the turn to draw.") | ftxui::dim
            : hand_row->Render();

    const int current_ap = combat.GetCurrentAp();
    const int next_ap = combat.GetNextAp();
    const int max_energy = player.GetMaxEnergy();
    const int total_ap = current_ap + next_ap;
    std::string next_turn = "Next turn: " + std::to_string(current_ap) + " + " +
                            std::to_string(next_ap) + " = " +
                            std::to_string(std::min(total_ap, max_energy)) +
                            " AP";
    if (total_ap > max_energy) {
      next_turn += " (capped at " + std::to_string(max_energy) + ")";
    }

    return ftxui::vbox({
        RenderStatusBar(player, "Battle", "Floor " + std::to_string(floor)),
        ftxui::separator() | ftxui::yflex_shrink,
        ftxui::hbox({knight, ftxui::filler(), enemy_row->Render()}),
        hand_view,
        ftxui::hbox({
            ftxui::vbox({
                ftxui::hbox({
                    ftxui::text("AP   ") | ftxui::bold,
                    // Let the dots give up columns before text or controls.
                    RenderApDots(current_ap, max_energy) | ftxui::xframe |
                        ftxui::xflex_shrink,
                    ftxui::text(" " + std::to_string(current_ap) + "/" +
                                std::to_string(max_energy)),
                }),
                ftxui::hbox({
                    ftxui::text("Next ") | ftxui::dim,
                    RenderApDots(next_ap, 0) | ftxui::xframe |
                        ftxui::xflex_shrink,
                    ftxui::text(" +" + std::to_string(next_ap)) | ftxui::dim,
                }),
            }) | ftxui::vcenter |
                ftxui::xflex_shrink,
            ftxui::filler(),
            ftxui::vbox({
                ftxui::text("Unused AP carries over (max " +
                            std::to_string(max_energy) + ")") |
                    ftxui::dim,
                ftxui::text(std::move(next_turn)),
                ftxui::text(
                    "Draw " +
                    std::to_string(player.GetDeck().GetDrawPileSize()) +
                    "  Discard " +
                    std::to_string(player.GetDeck().GetDiscardPileSize())),
            }) | ftxui::vcenter,
            ftxui::filler(),
            button_row->Render() | ftxui::vcenter,
        }),
        hints,
        log_view->Render(),
    });
  });

  return ftxui::CatchEvent(screen, [=](const ftxui::Event& event) {
    if (log_view->OnEvent(event)) {
      return true;
    }
    if (event == ftxui::Event::Escape && state->targeting_card != kNoCard) {
      state->targeting_card = kNoCard;
      hand_row->TakeFocus();
      return true;
    }
    if (event == ftxui::Event::Character('e')) {
      end_turn();
      return true;
    }
    if (event == ftxui::Event::Character('b')) {
      open_deck();
      return true;
    }
    return false;
  });
}
