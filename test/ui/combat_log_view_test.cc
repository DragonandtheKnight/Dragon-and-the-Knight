#include "ui/combat_log_view.h"

#include <cstddef>
#include <optional>
#include <string>

#include "card/card_factory.h"
#include "combat/combat.h"
#include "combat/combat_log.h"
#include "enemy/empty_enemy.h"
#include "enemy/goblin.h"
#include "ftxui/component/component_base.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/node.hpp"
#include "ftxui/screen/screen.hpp"
#include "gtest/gtest.h"
#include "player/player.h"
#include "ui/screen_text.h"

namespace {

using EventType = CombatLogEventType;
using Source = CombatLogSource;
using Target = CombatLogTarget;

ftxui::Component MakeView(const CombatLog& log) {
  return MakeCombatLogView(log, [](int slot) {
    if (slot == 0) {
      return std::string("Goblin");
    }
    if (slot == 1) {
      return std::string("Giant");
    }
    return slot == 2 ? std::string("Shaman") : std::string();
  });
}

void AddNumberedAction(CombatLog& log, int number) {
  log.AddEntry({EventType::kCardPlayed, "Entry " + std::to_string(number) + ".",
                Target::kNone, std::nullopt, 0, Source::kPlayer});
}

}  // namespace

TEST(CombatLogViewTest, ShowsAnEmptyLogMessage) {
  const CombatLog log;
  const auto view = MakeView(log);

  EXPECT_TRUE(Shows(view, "Combat Log"));
  EXPECT_TRUE(Shows(view, "No combat events yet."));
}

TEST(CombatLogViewTest, DrawsARoundedBorderWhenThreeOrMoreRowsFit) {
  CombatLog log;
  AddNumberedAction(log, 1);
  const auto view = MakeView(log);

  const auto screen = Draw(view);
  EXPECT_EQ(screen.CellAt(0, 0).character, "\u256D");
  EXPECT_EQ(screen.CellAt(screen.dimx() - 1, 0).character, "\u256E");
  EXPECT_EQ(screen.CellAt(0, screen.dimy() - 1).character, "\u2570");
  EXPECT_EQ(screen.CellAt(screen.dimx() - 1, screen.dimy() - 1).character,
            "\u256F");
  const auto title = FindText(screen, "Combat Log");
  const auto entry = FindText(screen, "Entry 1.");
  ASSERT_TRUE(title && entry);
  EXPECT_EQ(title->y, 0);
  EXPECT_EQ(entry->y, 1);
}

TEST(CombatLogViewTest, FormatsEveryEventTypeUsingLoggedValues) {
  const struct {
    CombatLogEntry entry;
    const char* text;
  } cases[] = {
      {{EventType::kRoundStarted, "", Target::kNone, std::nullopt, 0,
        Source::kNone, std::nullopt, 3},
       "Round 3"},
      {{EventType::kCardPlayed, "Strike", Target::kNone, std::nullopt, 0,
        Source::kPlayer},
       "Player plays Strike"},
      {{EventType::kEnemyAction, "Shaman heal all", Target::kNone, std::nullopt,
        0, Source::kEnemy, 2},
       "Shaman #3 uses Shaman heal all"},
      {{EventType::kDamage, "Strike", Target::kEnemy, 0, 3, Source::kPlayer},
       "Player -> Goblin #1: -3 HP"},
      {{EventType::kHeal, "Shaman heal all", Target::kEnemy, 0, 2,
        Source::kEnemy, 2},
       "Shaman #3 -> Goblin #1: +2 HP"},
      {{EventType::kShieldGained, "Giant defend", Target::kEnemy, 1, 12,
        Source::kEnemy, 1},
       "Giant #2 -> Giant #2: +12 Shield"},
      {{EventType::kShieldLost, "Goblin hit", Target::kPlayer, std::nullopt, 2,
        Source::kEnemy, 0},
       "Goblin #1 -> Player: -2 Shield"},
      {{EventType::kEnemyDefeated, "Strike", Target::kEnemy, 0, 0,
        Source::kPlayer},
       "Player -> Goblin #1: defeated"},
      {{EventType::kBuffAdded, "Continued Healing", Target::kNone, std::nullopt,
        0, Source::kPlayer, std::nullopt, 1, 4},
       "Player gains Continued Healing (4 left)"},
      {{EventType::kBuffTriggered, "Continued Healing", Target::kNone,
        std::nullopt, 0, Source::kPlayer, std::nullopt, 2, 4},
       "Player triggers Continued Healing (4 left)"},
      {{EventType::kBuffExpired, "Continued Healing", Target::kNone,
        std::nullopt, 0, Source::kPlayer, std::nullopt, 5, 0},
       "Player's Continued Healing expires"},
  };

  for (const auto& test : cases) {
    SCOPED_TRACE(test.text);
    CombatLog log;
    log.AddEntry(test.entry);
    EXPECT_TRUE(Shows(MakeView(log), test.text));
  }
}

TEST(CombatLogViewTest, KeepsChronologicalOrderAcrossRoundSeparators) {
  CombatLog log;
  log.AddEntry({EventType::kRoundStarted, "", Target::kNone, std::nullopt, 0,
                Source::kNone, std::nullopt, 1});
  log.AddEntry({EventType::kCardPlayed, "Strike", Target::kNone, std::nullopt,
                0, Source::kPlayer, std::nullopt, 1});
  log.AddEntry({EventType::kEnemyAction, "Goblin hit", Target::kNone,
                std::nullopt, 0, Source::kEnemy, 0, 1});
  log.AddEntry({EventType::kRoundStarted, "", Target::kNone, std::nullopt, 0,
                Source::kNone, std::nullopt, 2});

  const auto screen = Draw(MakeView(log));
  const auto first = FindText(screen, "Round 1");
  const auto played = FindText(screen, "Player plays Strike");
  const auto enemy = FindText(screen, "Goblin #1 uses Goblin hit");
  const auto second = FindText(screen, "Round 2");
  ASSERT_TRUE(first && played && enemy && second);
  EXPECT_LT(first->y, played->y);
  EXPECT_LT(played->y, enemy->y);
  EXPECT_LT(enemy->y, second->y);
}

TEST(CombatLogViewTest, OpensAtLatestAndPagesThroughHistory) {
  CombatLog log;
  for (int i = 1; i <= 18; ++i) {
    AddNumberedAction(log, i);
  }
  const auto view = MakeView(log);

  EXPECT_TRUE(Shows(view, "Entry 18."));
  EXPECT_FALSE(Shows(view, "Entry 12."));
  Press(view, ftxui::Event::PageUp);
  EXPECT_TRUE(Shows(view, "Entry 12."));
  EXPECT_FALSE(Shows(view, "Entry 18."));
  Press(view, ftxui::Event::PageUp);
  EXPECT_TRUE(Shows(view, "Entry 6."));
  EXPECT_FALSE(Shows(view, "Entry 12."));
  Press(view, ftxui::Event::PageDown);
  EXPECT_TRUE(Shows(view, "Entry 12."));
  Press(view, ftxui::Event::PageDown);
  EXPECT_TRUE(Shows(view, "Entry 18."));
}

TEST(CombatLogViewTest, NewEntriesKeepHistoryPositionUntilEndFollowsLatest) {
  CombatLog log;
  for (int i = 1; i <= 18; ++i) {
    AddNumberedAction(log, i);
  }
  const auto view = MakeView(log);
  Press(view, ftxui::Event::PageUp);

  AddNumberedAction(log, 19);
  EXPECT_TRUE(Shows(view, "Entry 12."));
  EXPECT_FALSE(Shows(view, "Entry 19."));

  Press(view, ftxui::Event::End);
  EXPECT_TRUE(Shows(view, "Entry 19."));
  AddNumberedAction(log, 20);
  EXPECT_TRUE(Shows(view, "Entry 20."));
}

TEST(CombatLogViewTest, HistoryKeepsItsFirstEntryAfterResizeAndAppend) {
  CombatLog log;
  for (int i = 1; i <= 7; ++i) {
    AddNumberedAction(log, i);
  }
  const auto view = MakeView(log);
  const auto draw_at_height = [&view](int height) {
    ftxui::Screen screen(kScreenWidth, height);
    ftxui::Render(screen, view->Render());
    return screen;
  };

  EXPECT_TRUE(FindText(draw_at_height(1), "Entry 7."));
  ASSERT_TRUE(view->OnEvent(ftxui::Event::PageUp));
  EXPECT_TRUE(FindText(draw_at_height(1), "Entry 6."));

  const auto taller = draw_at_height(8);
  EXPECT_FALSE(FindText(taller, "Entry 5."));
  EXPECT_TRUE(FindText(taller, "Entry 6."));
  EXPECT_TRUE(FindText(taller, "Entry 7."));

  AddNumberedAction(log, 8);
  const auto updated = draw_at_height(8);
  EXPECT_FALSE(FindText(updated, "Entry 5."));
  const auto first = FindText(updated, "Entry 6.");
  const auto last = FindText(updated, "Entry 8.");
  ASSERT_TRUE(first && last);
  EXPECT_EQ(last->y, first->y + 2);

  ASSERT_TRUE(view->OnEvent(ftxui::Event::PageDown));
  EXPECT_TRUE(FindText(draw_at_height(8), "Entry 3."));
  AddNumberedAction(log, 9);
  const auto latest = draw_at_height(8);
  EXPECT_FALSE(FindText(latest, "Entry 3."));
  EXPECT_TRUE(FindText(latest, "Entry 9."));
}

TEST(PostBattleLogSnapshotTest,
     KeepsEntriesAndSlotNamesAfterCombatIsDestroyed) {
  CombatLogSnapshot saved;
  {
    Player player("Knight", 50, 3);
    Goblin goblin(1, 1);
    EmptyEnemy empty(1, 0);
    Combat combat(player, {&empty, &goblin, &empty, &empty});
    player.GetDeck().AddCard(CardFactory::CreateStrike());
    combat.StartBattle();
    goblin.TakeDamage(goblin.GetHp() - 2);
    ASSERT_TRUE(combat.UseCard(0, 1));
    ASSERT_TRUE(combat.IsOver());
    saved = CaptureCombatLogSnapshot(combat);
  }

  const auto& entries = saved.log.GetEntries();
  ASSERT_EQ(entries.size(), 4u);
  EXPECT_EQ(entries.back().type, EventType::kEnemyDefeated);
  EXPECT_EQ(entries.back().enemy_slot, 1);
  ASSERT_EQ(saved.enemy_names.size(),
            static_cast<std::size_t>(Combat::kMaxEnemySlots));
  EXPECT_TRUE(saved.enemy_names[0].empty());
  EXPECT_EQ(saved.enemy_names[1], "Goblin");
  EXPECT_TRUE(saved.enemy_names[2].empty());
  EXPECT_TRUE(saved.enemy_names[3].empty());

  const auto view = MakeCombatLogView(
      saved.log, [&saved](int slot) { return saved.enemy_names.at(slot); });
  EXPECT_TRUE(Shows(view, "Player plays Strike"));
  EXPECT_TRUE(Shows(view, "Player -> Goblin #2: -2 HP"));
  EXPECT_TRUE(Shows(view, "Player -> Goblin #2: defeated"));
}
