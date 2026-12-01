#pragma once

#include <functional>
#include <string>
#include <vector>

#include "card/card.h"
#include "card/effect_context.h"

struct BuffInfo {
  std::string name;
  std::string description;
  int remaining_rounds;
};

struct BuffTickHooks {
  // Any effect callback overrides apply only to this tick.
  std::function<void(const Card&, EffectContext&, int)> before_tick;
  std::function<void(const Card&)> on_expired;
};

class Buff {
 public:
  void AddBuff(const Card& card, int count);
  int GetRemainingRounds(const std::string& name) const;
  std::vector<BuffInfo> GetBuffs() const;
  void ApplyBuffs(EffectContext& ctx, const BuffTickHooks& hooks = {});

 private:
  std::vector<std::vector<Card>> buffs_;
};
