#include "ui/combat_log_view.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "combat/combat.h"
#include "combat/combat_log.h"
#include "enemy/enemy.h"
#include "ftxui/component/component.hpp"
#include "ftxui/component/event.hpp"
#include "ftxui/dom/elements.hpp"
#include "ftxui/dom/node.hpp"
#include "ftxui/screen/box.hpp"
#include "ui/widgets.h"

namespace {

constexpr int kPageSize = 6;
using EnemyNameResolver = std::function<std::string(int)>;

std::string EnemyLabel(std::optional<int> slot,
                       const EnemyNameResolver& enemy_name) {
  if (!slot || *slot < 0) {
    return "Enemy";
  }
  const std::string name = enemy_name ? enemy_name(*slot) : std::string();
  return (name.empty() ? "Enemy" : name) + " #" +
         std::to_string(static_cast<std::int64_t>(*slot) + 1);
}

std::string SourceLabel(const CombatLogEntry& entry,
                        const EnemyNameResolver& enemy_name) {
  switch (entry.source) {
    case CombatLogSource::kPlayer:
      return "Player";
    case CombatLogSource::kEnemy:
      return EnemyLabel(entry.source_enemy_slot, enemy_name);
    case CombatLogSource::kNone:
      return "Unknown source";
  }
  return "Unknown source";
}

std::string TargetLabel(const CombatLogEntry& entry,
                        const EnemyNameResolver& enemy_name) {
  switch (entry.target) {
    case CombatLogTarget::kPlayer:
      return "Player";
    case CombatLogTarget::kEnemy:
      return EnemyLabel(entry.enemy_slot, enemy_name);
    case CombatLogTarget::kNone:
      return "Unknown target";
  }
  return "Unknown target";
}

std::string FormatEntry(const CombatLogEntry& entry,
                        const EnemyNameResolver& enemy_name) {
  const std::string source = SourceLabel(entry, enemy_name);
  const auto change_line = [&](const std::string& change) {
    return source + " -> " + TargetLabel(entry, enemy_name) + ": " + change;
  };

  switch (entry.type) {
    case CombatLogEventType::kRoundStarted:
      return "Round " + std::to_string(entry.round_number);
    case CombatLogEventType::kCardPlayed:
      return source + " plays " + entry.action_name;
    case CombatLogEventType::kEnemyAction:
      return source + " uses " + entry.action_name;
    case CombatLogEventType::kDamage:
      return change_line("-" + std::to_string(entry.amount) + " HP");
    case CombatLogEventType::kHeal:
      return change_line("+" + std::to_string(entry.amount) + " HP");
    case CombatLogEventType::kShieldGained:
      return change_line("+" + std::to_string(entry.amount) + " Shield");
    case CombatLogEventType::kShieldLost:
      return change_line("-" + std::to_string(entry.amount) + " Shield");
    case CombatLogEventType::kEnemyDefeated:
      return change_line("defeated");
    case CombatLogEventType::kBuffAdded:
    case CombatLogEventType::kBuffTriggered: {
      const char* verb = entry.type == CombatLogEventType::kBuffAdded
                             ? " gains "
                             : " triggers ";
      std::string line = source + verb + entry.action_name;
      if (entry.buff_remaining_rounds) {
        line += " (" + std::to_string(*entry.buff_remaining_rounds) + " left)";
      }
      return line;
    }
    case CombatLogEventType::kBuffExpired:
      return source + "'s " + entry.action_name + " expires";
  }
  return "";
}

struct LogPage {
  // An unset position follows the newest entries. An absolute position keeps
  // history in place when entries are appended.
  std::optional<std::size_t> history_start;
  std::size_t visible = kPageSize;

  std::size_t Latest(std::size_t count) const {
    return count > visible ? count - visible : 0;
  }

  std::size_t Start(std::size_t count) const {
    return history_start && *history_start < count ? *history_start
                                                   : Latest(count);
  }
};

class CombatLogPanel : public ftxui::Node {
 public:
  CombatLogPanel(const CombatLog& log, const EnemyNameResolver& enemy_name,
                 std::shared_ptr<LogPage> page)
      : log_(log), enemy_name_(enemy_name), page_(std::move(page)) {}

  void ComputeRequirement() override {
    requirement_ = {};
    requirement_.min_y = 1;
    requirement_.flex_grow_y = 1;
  }

  void SetBox(ftxui::Box box) override {
    Node::SetBox(box);
    children_.clear();
    if (box.IsEmpty()) {
      return;
    }

    const int height = box.y_max - box.y_min + 1;
    const bool framed = height >= 3;
    page_->visible = std::clamp(height - (framed ? 2 : 0), 1, kPageSize);
    const auto& entries = log_.GetEntries();
    const std::size_t start = page_->Start(entries.size());
    const std::size_t stop = std::min(start + page_->visible, entries.size());

    auto title = ftxui::text("Combat Log") | ftxui::bold;
    ftxui::Elements rows;
    if (entries.empty()) {
      rows.push_back(ftxui::text("No combat events yet.") | ftxui::dim);
    }
    for (std::size_t i = start; i < stop; ++i) {
      auto row = ftxui::text(FormatEntry(entries[i], enemy_name_));
      if (entries[i].type == CombatLogEventType::kRoundStarted) {
        row = std::move(row) | ftxui::bold;
      }
      rows.push_back(std::move(row));
    }

    ftxui::Element content;
    if (framed) {
      auto header = ftxui::hbox({ftxui::text(" "), std::move(title),
                                 ftxui::text("  "),
                                 RenderKeyHints({{"End", "latest"}}),
                                 ftxui::text(" ")});
      content = ftxui::window(std::move(header), ftxui::vbox(std::move(rows)),
                              ftxui::ROUNDED);
    } else {
      rows.front() = ftxui::hbox(
          {std::move(title), ftxui::text("  "), std::move(rows.front())});
      content = ftxui::vbox(std::move(rows));
    }
    content->ComputeRequirement();
    content->SetBox(box);
    children_.push_back(std::move(content));
  }

 private:
  const CombatLog& log_;
  EnemyNameResolver enemy_name_;
  std::shared_ptr<LogPage> page_;
};

}  // namespace

CombatLogSnapshot CaptureCombatLogSnapshot(const Combat& combat) {
  CombatLogSnapshot snapshot{combat.GetLog(), {}};
  snapshot.enemy_names.reserve(Combat::kMaxEnemySlots);
  for (int slot = 0; slot < Combat::kMaxEnemySlots; ++slot) {
    snapshot.enemy_names.push_back(
        EnemyDisplayName(combat.GetEnemy(slot)->GetName()));
  }
  return snapshot;
}

ftxui::Component MakeCombatLogView(const CombatLog& log,
                                   EnemyNameResolver enemy_name) {
  const auto page = std::make_shared<LogPage>();
  auto view = ftxui::Renderer([&log, page, enemy_name = std::move(enemy_name)] {
    return std::make_shared<CombatLogPanel>(log, enemy_name, page);
  });

  return ftxui::CatchEvent(view, [&log, page](const ftxui::Event& event) {
    const std::size_t count = log.GetEntries().size();
    const std::size_t start = page->Start(count);
    if (event == ftxui::Event::PageUp) {
      if (start > 0) {
        page->history_start = start > page->visible ? start - page->visible : 0;
      }
      return true;
    }
    if (event == ftxui::Event::PageDown &&
        start + page->visible < page->Latest(count)) {
      page->history_start = start + page->visible;
      return true;
    }
    if (event == ftxui::Event::PageDown || event == ftxui::Event::End) {
      page->history_start.reset();
      return true;
    }
    return false;
  });
}

ftxui::Component WithPostBattleLog(
    ftxui::Component result,
    std::shared_ptr<const CombatLogSnapshot> snapshot) {
  if (!snapshot) {
    return result;
  }

  // The resolver keeps the snapshot alive for the view's borrowed log.
  const auto log_view = MakeCombatLogView(snapshot->log, [snapshot](int slot) {
    const auto& names = snapshot->enemy_names;
    return slot >= 0 && static_cast<std::size_t>(slot) < names.size()
               ? names[slot]
               : std::string();
  });
  const auto showing_log = std::make_shared<bool>(false);
  const auto open_log = [log_view, showing_log] {
    log_view->OnEvent(ftxui::Event::End);
    *showing_log = true;
  };
  const auto button = ActionButton("View Combat Log", open_log);
  const auto layout = ftxui::Container::Vertical({result, button});
  const auto screen = ftxui::Renderer(layout, [=] {
    if (*showing_log) {
      auto hints = RenderKeyHints({{"PgUp/PgDn", "history"}, {"Esc", "back"}});
      return ftxui::vbox({log_view->Render(), std::move(hints)});
    }
    auto controls = ftxui::hbox(
        {button->Render(), ftxui::text("  "), RenderKeyHints({{"l", "log"}})});
    return ftxui::vbox({result->Render(), std::move(controls) | ftxui::center});
  });
  return ftxui::CatchEvent(screen, [=](const ftxui::Event& event) {
    if (*showing_log) {
      if (event == ftxui::Event::Escape) {
        *showing_log = false;
        result->TakeFocus();
      } else {
        log_view->OnEvent(event);
      }
      return true;
    }
    if (event == ftxui::Event::Character('l')) {
      open_log();
      return true;
    }
    // Result-page shortcuts stay available while the log button has focus.
    return button->Focused() &&
           (event.is_character() || event == ftxui::Event::Escape) &&
           result->OnEvent(event);
  });
}
