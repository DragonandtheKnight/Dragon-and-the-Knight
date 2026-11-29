#pragma once

namespace card_factory_internal {

enum class CardPool { kReward, kShop };

struct CardPoolEligibility {
  bool reward = false;
  bool shop = false;
};

constexpr bool IsEligibleForPool(CardPoolEligibility eligibility,
                                 CardPool pool) {
  return pool == CardPool::kReward ? eligibility.reward : eligibility.shop;
}

}  // namespace card_factory_internal
