#include "game/game.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <utility>
#include <vector>

#include "card/card_factory.h"
#include "card/effect_context.h"
#include "enemy/dragon.h"
#include "enemy/empty_enemy.h"
#include "enemy/enemy_type.h"
#include "enemy/giant.h"
#include "enemy/goblin.h"
#include "enemy/shaman.h"
#include "enemy/slime.h"
#include "game/card_sampling.h"
#include "level/combat_level.h"
#include "level/entertainment.h"
#include "level/event.h"
#include "level/level_type.h"
#include "level/rest.h"

namespace {

constexpr int kRestHeal = 20;
constexpr int kEntertainmentCost = 10;
constexpr int kBossGold = 50;
constexpr std::size_t kShopOffers = 4;
constexpr std::size_t kLootChoices = 2;

std::unique_ptr<Enemy> MakeEnemy(const EnemySpec& spec, uint32_t seed) {
  switch (spec.type) {
    case EnemyType::kSlime:
    case EnemyType::kSlimeHuge:
    case EnemyType::kSlimeKing:
      return std::make_unique<Slime>(spec.level, seed);
    case EnemyType::kGoblin:
    case EnemyType::kGoblinCaptain:
    case EnemyType::kGoblinKing:
      return std::make_unique<Goblin>(spec.level, seed);
    case EnemyType::kShaman:
    case EnemyType::kShamanLeader:
    case EnemyType::kShamanKing:
      return std::make_unique<Shaman>(spec.level, seed);
    case EnemyType::kGiantBaby:
    case EnemyType::kGiant:
    case EnemyType::kGiantKing:
      return std::make_unique<Giant>(spec.level, seed);
    default:
      throw std::invalid_argument("An encounter holds a non-regular enemy");
  }
}

}  // namespace

Game::Game(Difficulty difficulty, uint32_t seed)
    : difficulty_(difficulty),
      rng_(seed),
      player_("Knight", SettingsFor(difficulty).max_hp, rng_.NextU32()) {
  for (const Card& card : CardFactory::CreateInitialDeck()) {
    player_.GetDeck().AddCard(card);
  }
  BuildFloor();
}

const Player& Game::GetPlayer() const { return player_; }

const FloorMap& Game::GetMap() const { return map_; }

int Game::GetFloor() const { return floor_; }

bool Game::IsFinalFloor() const { return floor_ == kFloors; }

Difficulty Game::GetDifficulty() const { return difficulty_; }

DifficultySettings Game::SettingsFor(Difficulty difficulty) {
  switch (difficulty) {
    case Difficulty::kSimple:
      return {100, {-1, 10, 65, 25}, false, {100, 100, 20, 5}, 5, 15, 3, 100};
    case Difficulty::kNormal:
      return {80, {0, 10, 50, 40}, false, {140, 85, 12, 10}, 5, 15, 3, 100};
    case Difficulty::kHard:
      return {60, {1, 5, 45, 50}, true, {150, 70, 10, 10}, 3, 0, 2, 50};
  }
  return SettingsFor(Difficulty::kNormal);
}

void Game::BuildFloor() {
  map_ = FloorMap();
  map_.GenerateMap(
      [this](int id, LevelType, bool is_final_level) {
        return MakeLevel(id, is_final_level);
      },
      rng_, floor_, SettingsFor(difficulty_).encounters);
}

// The first column is always a battle so every floor opens with one.
std::unique_ptr<Level> Game::MakeLevel(int id, bool is_final_level) {
  if (id == FloorMap::kStartId || is_final_level ||
      FloorMap::ColumnOf(id) == 0) {
    return std::make_unique<CombatLevel>(id, is_final_level);
  }
  const int roll = rng_.UniformInt(1, 100);
  if (roll <= 50) {
    return std::make_unique<CombatLevel>(id, false);
  }
  if (roll <= 65) {
    return std::make_unique<Event>(id, rng_);
  }
  if (roll <= 78) {
    std::vector<Card> cards =
        SampleCardsByRarity(CardFactory::GetShopPool(), kShopOffers, rng_);
    std::vector<int> prices;
    prices.reserve(cards.size());
    for (const Card& card : cards) {
      prices.push_back(card.GetPrice());
    }
    return std::make_unique<Shop>(id, std::move(cards), std::move(prices));
  }
  if (roll <= 90) {
    return std::make_unique<Rest>(id, kRestHeal);
  }
  return std::make_unique<Entertainment>(id, kEntertainmentCost, rng_);
}

bool Game::EnterLevel(int id) {
  if (combat_ != nullptr || pending_.has_value() || !map_.MoveTo(id)) {
    return false;
  }
  Level* level = map_.GetCurrentLevel();
  if (level->GetType() == LevelType::kCombat) {
    StartBattle(level->IsFinalLevel());
  } else {
    level->Enter(player_);
  }
  return true;
}

const Level* Game::GetCurrentLevel() const { return map_.GetCurrentLevel(); }

void Game::StartBattle(bool boss) {
  combat_.reset();
  enemies_.clear();
  boss_battle_ = boss;
  loot_granted_ = false;
  loot_gold_ = 0;
  loot_cards_.clear();
  loot_offer_ = LootOffer{};

  if (boss) {
    enemies_.push_back(std::make_unique<Dragon>(floor_, rng_.NextU32()));
    if (IsFinalFloor() && SettingsFor(difficulty_).escorted_final_boss) {
      for (int level = 1; level < floor_; ++level) {
        auto escort = std::make_unique<Dragon>(level, rng_.NextU32());
        escort->SetMaxHp(escort->GetMaxHp() * kEscortHpPercent / 100);
        enemies_.push_back(std::move(escort));
      }
    }
  } else {
    const int id = map_.GetCurrentLevel()->GetId();
    for (const EnemySpec& spec : map_.GetEncounter(id)) {
      enemies_.push_back(MakeEnemy(spec, rng_.NextU32()));
    }
  }
  while (static_cast<int>(enemies_.size()) < Combat::kMaxEnemySlots) {
    enemies_.push_back(std::make_unique<EmptyEnemy>(floor_, 0));
  }

  std::vector<Enemy*> slots;
  for (const std::unique_ptr<Enemy>& enemy : enemies_) {
    slots.push_back(enemy.get());
  }
  combat_ = std::make_unique<Combat>(player_, slots);
  combat_->SetRules(SettingsFor(difficulty_).combat);
  combat_->StartBattle();
}

const Combat* Game::GetCombat() const { return combat_.get(); }

bool Game::IsBossBattle() const { return boss_battle_; }

bool Game::PlayCard(int hand_index, int target_slot) {
  if (GetBattleResult() != BattleResult::kOngoing ||
      !combat_->UseCard(hand_index, target_slot)) {
    return false;
  }
  GrantLootIfWon();
  return true;
}

bool Game::EndTurn() {
  if (GetBattleResult() != BattleResult::kOngoing) {
    return false;
  }
  combat_->EndRound();
  GrantLootIfWon();
  return true;
}

BattleResult Game::GetBattleResult() const {
  if (combat_ == nullptr) {
    return BattleResult::kNone;
  }
  if (!player_.IsAlive()) {
    return BattleResult::kLost;
  }
  return combat_->IsOver() ? BattleResult::kWon : BattleResult::kOngoing;
}

void Game::GrantLootIfWon() {
  if (loot_granted_ || GetBattleResult() != BattleResult::kWon) {
    return;
  }
  loot_granted_ = true;
  loot_gold_ = boss_battle_ ? kBossGold : rng_.UniformInt(10, 20) + 5 * floor_;
  player_.GainGold(loot_gold_);
  if (boss_battle_) {
    loot_cards_ = SampleBossLoot(rng_);
    loot_offer_ = LootOffer{};
    loot_offer_.picks_left = kBossLootPicks;
  } else {
    loot_cards_ = SampleCardsByRarity(CardFactory::GetRewardPool(),
                                      kLootChoices, rng_);
    loot_offer_ = BattleLootOffer(player_.GetHp(), player_.GetMaxHp(),
                                  SettingsFor(difficulty_), max_hp_rewards_);
  }
}

LootOffer Game::BattleLootOffer(int hp, int max_hp,
                                const DifficultySettings& settings,
                                int max_hp_rewards) {
  LootOffer offer;
  offer.picks_left = 1;
  offer.recovery_raises_max_hp =
      hp * 100 >= max_hp * kHealthyPercent &&
      max_hp_rewards < settings.max_hp_rewards_per_floor;
  offer.recovery_amount =
      offer.recovery_raises_max_hp ? settings.loot_max_hp : settings.loot_heal;
  offer.recovery = offer.recovery_amount > 0;
  return offer;
}

int Game::GetLootGold() const { return loot_gold_; }

const std::vector<Card>& Game::GetLootCards() const { return loot_cards_; }

const LootOffer& Game::GetLootOffer() const { return loot_offer_; }

bool Game::PickLootCard(int index) {
  if (!loot_granted_ || pending_.has_value() || loot_offer_.picks_left <= 0 ||
      index < 0 || index >= static_cast<int>(loot_cards_.size())) {
    return false;
  }
  pending_ = PendingCard{loot_cards_[index], std::nullopt, index};
  return true;
}

bool Game::TakeLootRecovery() {
  if (!loot_granted_ || pending_.has_value() || !loot_offer_.recovery) {
    return false;
  }
  if (loot_offer_.recovery_raises_max_hp) {
    player_.IncreaseMaxHp(loot_offer_.recovery_amount);
    ++max_hp_rewards_;
  } else {
    player_.Heal(loot_offer_.recovery_amount);
  }
  loot_offer_ = LootOffer{};
  loot_cards_.clear();
  return true;
}

void Game::FinishLoot() {
  if (!loot_granted_) {
    return;
  }
  pending_.reset();
  combat_.reset();
  enemies_.clear();
  loot_cards_.clear();
  loot_offer_ = LootOffer{};
  loot_granted_ = false;
  player_.ResetShield();
  if (boss_battle_) {
    const int missing = player_.GetMaxHp() - player_.GetHp();
    player_.Heal(
        ScaleByPercent(missing, SettingsFor(difficulty_).boss_heal_percent));
  }
}

const Shop* Game::GetShop() const {
  const Level* level = map_.GetCurrentLevel();
  if (level == nullptr || level->GetType() != LevelType::kShop) {
    return nullptr;
  }
  return static_cast<const Shop*>(level);
}

bool Game::PickShopCard(int index) {
  const Shop* shop = GetShop();
  if (shop == nullptr || pending_.has_value() || index < 0 ||
      index >= static_cast<int>(shop->GetCards().size()) ||
      player_.GetGold() < shop->GetPrices()[index]) {
    return false;
  }
  pending_ = PendingCard{shop->GetCards()[index], index, std::nullopt};
  return true;
}

bool Game::BuyHeal() {
  if (GetShop() == nullptr || player_.GetHp() == player_.GetMaxHp() ||
      !player_.SpendGold(kHealPrice)) {
    return false;
  }
  player_.Heal(kHealAmount);
  return true;
}

const Card* Game::GetPendingCard() const {
  return pending_.has_value() ? &pending_->card : nullptr;
}

bool Game::ConfirmExchange(int deck_index) {
  Deck& deck = player_.GetDeck();
  if (!pending_.has_value() || deck_index < 0 ||
      deck_index >= static_cast<int>(deck.GetCards().size())) {
    return false;
  }
  if (pending_->shop_index.has_value()) {
    Shop* shop = static_cast<Shop*>(map_.GetCurrentLevel());
    if (!shop->ConfirmExchange(player_, *pending_->shop_index, deck_index)) {
      return false;
    }
  } else {
    deck.RemoveCard(deck_index);
    deck.AddCard(pending_->card);
    loot_cards_.erase(loot_cards_.begin() + *pending_->loot_index);
    // Taking a card closes the recovery choice.
    loot_offer_.recovery = false;
    if (--loot_offer_.picks_left <= 0) {
      loot_cards_.clear();
    }
  }
  pending_.reset();
  return true;
}

void Game::CancelExchange() { pending_.reset(); }

bool Game::ChooseEventOption(int choice) {
  Level* level = map_.GetCurrentLevel();
  if (level == nullptr || level->GetType() != LevelType::kEvent) {
    return false;
  }
  Event* event = static_cast<Event*>(level);
  if (choice < 0 || choice >= static_cast<int>(event->GetChoices().size())) {
    return false;
  }
  event->ApplyChoice(player_, choice);
  return true;
}

bool Game::NextFloor() {
  if (IsFinalFloor() || combat_ != nullptr) {
    return false;
  }
  ++floor_;
  max_hp_rewards_ = 0;
  BuildFloor();
  return true;
}
