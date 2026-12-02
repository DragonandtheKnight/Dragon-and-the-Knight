#include "combat/buff.h"

#include <string>
#include <utility>
#include <vector>

namespace {

class ScopedEffectCallbacks {
 public:
  explicit ScopedEffectCallbacks(EffectContext& context)
      : context_(context),
        before_(context.before_effect),
        after_(context.after_effect) {}

  ScopedEffectCallbacks(const ScopedEffectCallbacks&) = delete;
  ScopedEffectCallbacks& operator=(const ScopedEffectCallbacks&) = delete;

  ~ScopedEffectCallbacks() {
    context_.before_effect = std::move(before_);
    context_.after_effect = std::move(after_);
  }

 private:
  EffectContext& context_;
  EffectContext::EffectCallback before_;
  EffectContext::EffectCallback after_;
};

}  // namespace

void Buff::AddBuff(const Card& card, int count) {
  if (count <= 0) {
    return;
  }
  int i, j, size = buffs_.size();
  for (i = 0; i < size; i++) {
    if (buffs_[i].front().GetName() == card.GetName()) {
      for (j = 0; j < count; j++) {
        buffs_[i].push_back(card);
      }
      return;
    }
  }
  buffs_.push_back(std::vector<Card>());
  for (j = 0; j < count; j++) {
    buffs_[size].push_back(card);
  }
  return;
}

int Buff::GetRemainingRounds(const std::string& name) const {
  int i, size = buffs_.size();
  for (i = 0; i < size; i++) {
    if (buffs_[i].front().GetName() == name) {
      return buffs_[i].size();
    }
  }
  return 0;
}

std::vector<BuffInfo> Buff::GetBuffs() const {
  std::vector<BuffInfo> result;
  int i, size = buffs_.size();
  for (i = 0; i < size; i++) {
    result.push_back({buffs_[i].front().GetName(),
                      buffs_[i].front().GetDescription(),
                      GetRemainingRounds(buffs_[i].front().GetName())});
  }
  return result;
}

void Buff::ApplyBuffs(EffectContext& ctx, const BuffTickHooks& hooks) {
  int i;
  for (i = 0; i < buffs_.size(); i++) {
    if (buffs_[i].empty()) {
      buffs_.erase(buffs_.begin() + i);
      i--;
      continue;
    }
    Card card = buffs_[i].front();
    if (hooks.before_tick) {
      const ScopedEffectCallbacks restore_callbacks(ctx);
      hooks.before_tick(card, ctx, static_cast<int>(buffs_[i].size()));
      card.ApplyEffect(ctx);
    } else {
      card.ApplyEffect(ctx);
    }
    buffs_[i].erase(buffs_[i].begin());
    if (buffs_[i].empty()) {
      buffs_.erase(buffs_.begin() + i);
      i--;
      if (hooks.on_expired) {
        hooks.on_expired(card);
      }
    }
  }
}
