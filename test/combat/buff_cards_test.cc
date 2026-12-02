#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "card/card.h"
#include "card/card_factory.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "card/target_type.h"
#include "combat/combat.h"
#include "combat/combat_log.h"
#include "enemy/empty_enemy.h"
#include "enemy/goblin.h"
#include "gtest/gtest.h"
#include "player/player.h"

namespace {

constexpr std::uint32_t kSeed = 42;

class SilentSkillCombat : public Combat {
 public:
  SilentSkillCombat(Player& player, const std::vector<Enemy*>& slots)
      : Combat(player, slots) {}

 private:
  const Card* GetSkillCard(EnemySkill) const override { return nullptr; }
};

const Card* FindCard(const std::vector<Card>& pool, const char* name) {
  const auto card = std::find_if(
      pool.begin(), pool.end(),
      [name](const Card& candidate) { return candidate.GetName() == name; });
  return card == pool.end() ? nullptr : &*card;
}

class CombatBuffLoggingTest : public ::testing::Test {
 protected:
  void StartWithCard(const Card& card) {
    player_.GetDeck().AddCard(card);
    combat_.StartBattle();
  }

  bool PlayCard(const char* name) {
    const auto& hand = player_.GetDeck().GetHand();
    const Card* card = FindCard(hand, name);
    return card != nullptr &&
           combat_.UseCard(static_cast<int>(card - hand.data()), -1);
  }

  const std::vector<CombatLogEntry>& Entries() const {
    return combat_.GetLog().GetEntries();
  }

  Player player_{"Knight", 100, kSeed};
  Goblin first_{1, kSeed};
  Goblin second_{1, kSeed + 1};
  EmptyEnemy empty_{0, kSeed + 2};
  SilentSkillCombat combat_{player_, {&first_, &empty_, &empty_, &second_}};
};

void ExpectBuffEvent(const CombatLogEntry& entry, CombatLogEventType type,
                     const char* name, int round, int remaining_rounds) {
  EXPECT_EQ(entry.type, type);
  EXPECT_EQ(entry.action_name, name);
  EXPECT_EQ(entry.round_number, round);
  EXPECT_EQ(entry.buff_remaining_rounds, remaining_rounds);
  EXPECT_EQ(entry.source, CombatLogSource::kPlayer);
  EXPECT_FALSE(entry.source_enemy_slot.has_value());
  EXPECT_EQ(entry.target, CombatLogTarget::kNone);
  EXPECT_EQ(entry.amount, 0);
}

void ExpectBuffChange(const CombatLogEntry& entry, CombatLogEventType type,
                      const char* name, int round, int amount,
                      CombatLogTarget target,
                      std::optional<int> enemy_slot = std::nullopt) {
  EXPECT_EQ(entry.type, type);
  EXPECT_EQ(entry.action_name, name);
  EXPECT_EQ(entry.round_number, round);
  EXPECT_EQ(entry.amount, amount);
  EXPECT_EQ(entry.source, CombatLogSource::kPlayer);
  EXPECT_FALSE(entry.source_enemy_slot.has_value());
  EXPECT_EQ(entry.target, target);
  EXPECT_EQ(entry.enemy_slot, enemy_slot);
}

}  // namespace

TEST(BuffCardsTest, HealingSpellMetadataAndTargets) {
  const Card card = CardFactory::CreateHealingSpell();
  EXPECT_EQ(card.GetName(), "Healing Spell");
  EXPECT_FALSE(card.GetDescription().empty());
  EXPECT_EQ(card.GetRarity(), CardRarity::kVeryRare);
  EXPECT_EQ(card.GetType(), CardType::kHeal);
  EXPECT_EQ(card.GetCost(), 2);
  EXPECT_EQ(card.GetPrice(), 80);
  EXPECT_EQ(card.GetEffectTargetTypes(),
            (std::vector<TargetType>{TargetType::kSelf}));
}

TEST(BuffCardsTest, HealingSpellHealsTenHpForThreeRounds) {
  Player player("Knight", 100, kSeed);
  player.TakeDamage(50);
  Goblin enemy(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  SilentSkillCombat combat(player, {&enemy, &empty, &empty, &empty});

  player.GetDeck().AddCard(CardFactory::CreateHealingSpell());
  combat.StartBattle();

  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(combat.GetCurrentAp(), 1);
  EXPECT_EQ(player.GetHp(), 50);
  EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Healing Spell"), 3);

  for (int round = 1; round <= 3; ++round) {
    combat.EndRound();
    EXPECT_EQ(player.GetHp(), 50 + 10 * round);
    EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Healing Spell"), 3 - round);
  }

  combat.EndRound();
  EXPECT_EQ(player.GetHp(), 80);
  EXPECT_TRUE(combat.GetBuff().GetBuffs().empty());
}

TEST(BuffCardsTest, HealingPotionHealsThreeHpForFiveRounds) {
  const auto pool = CardFactory::GetRewardPool(CardRarity::kCommon);
  const Card* card = FindCard(pool, "Healing Potion");
  ASSERT_NE(card, nullptr);
  EXPECT_EQ(card->GetType(), CardType::kHeal);
  EXPECT_EQ(card->GetCost(), 1);

  Player player("Knight", 100, kSeed);
  player.TakeDamage(30);
  Goblin enemy(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  SilentSkillCombat combat(player, {&enemy, &empty, &empty, &empty});
  player.GetDeck().AddCard(*card);
  combat.StartBattle();

  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(combat.GetCurrentAp(), 2);
  EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Healing Potion"), 5);

  for (int round = 1; round <= 5; ++round) {
    combat.EndRound();
    EXPECT_EQ(player.GetHp(), 70 + 3 * round);
    EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Healing Potion"), 5 - round);
  }

  combat.EndRound();
  EXPECT_EQ(player.GetHp(), 85);
}

TEST(BuffCardsTest, DefensePotionGrantsFourShieldForFiveRounds) {
  const auto pool = CardFactory::GetRewardPool(CardRarity::kRare);
  const Card* card = FindCard(pool, "Defense Potion");
  ASSERT_NE(card, nullptr);
  EXPECT_EQ(card->GetType(), CardType::kDefense);
  EXPECT_EQ(card->GetCost(), 1);

  Player player("Knight", 100, kSeed);
  Goblin enemy(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  SilentSkillCombat combat(player, {&enemy, &empty, &empty, &empty});
  player.GetDeck().AddCard(*card);
  combat.StartBattle();

  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(combat.GetCurrentAp(), 2);
  EXPECT_EQ(player.GetShield(), 0);
  EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Defense Potion"), 5);
  player.AddShield(7);

  for (int round = 1; round <= 5; ++round) {
    combat.EndRound();
    EXPECT_EQ(player.GetShield(), 4);
    EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Defense Potion"), 5 - round);
  }

  combat.EndRound();
  EXPECT_EQ(player.GetShield(), 0);
}

TEST(BuffCardsTest, DefenseSpellGrantsTwelveShieldForThreeRounds) {
  const auto pool = CardFactory::GetRewardPool(CardRarity::kVeryRare);
  const Card* card = FindCard(pool, "Defense Spell");
  ASSERT_NE(card, nullptr);
  EXPECT_EQ(card->GetType(), CardType::kDefense);
  EXPECT_EQ(card->GetCost(), 2);
  EXPECT_EQ(card->GetPrice(), 80);

  Player player("Knight", 100, kSeed);
  Goblin enemy(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  SilentSkillCombat combat(player, {&enemy, &empty, &empty, &empty});
  player.GetDeck().AddCard(*card);
  combat.StartBattle();

  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(combat.GetCurrentAp(), 1);
  EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Defense Spell"), 3);

  for (int round = 1; round <= 3; ++round) {
    combat.EndRound();
    EXPECT_EQ(player.GetShield(), 12);
    EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Defense Spell"), 3 - round);
  }

  combat.EndRound();
  EXPECT_EQ(player.GetShield(), 0);
}

TEST(BuffCardsTest, ContinuedDamageHitsAllLivingEnemiesForFourRounds) {
  const auto pool = CardFactory::GetRewardPool(CardRarity::kCommon);
  const Card* card = FindCard(pool, "Continued Damage");
  ASSERT_NE(card, nullptr);
  EXPECT_EQ(card->GetType(), CardType::kAttack);
  EXPECT_EQ(card->GetCost(), 1);

  Player player("Knight", 100, kSeed);
  Goblin first(1, kSeed);
  Goblin second(1, kSeed + 1);
  Goblin weakened(1, kSeed + 2);
  weakened.TakeDamage(weakened.GetHp() - 2);
  EmptyEnemy empty(0, kSeed + 3);
  SilentSkillCombat combat(player, {&first, &empty, &second, &weakened});
  player.GetDeck().AddCard(*card);
  combat.StartBattle();

  const int first_hp = first.GetHp();
  const int second_hp = second.GetHp();
  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(combat.GetCurrentAp(), 2);
  EXPECT_EQ(first.GetHp(), first_hp);
  EXPECT_EQ(second.GetHp(), second_hp);
  EXPECT_EQ(weakened.GetHp(), 2);
  EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Continued Damage"), 4);

  for (int round = 1; round <= 4; ++round) {
    combat.EndRound();
    EXPECT_EQ(first.GetHp(), first_hp - 3 * round);
    EXPECT_EQ(second.GetHp(), second_hp - 3 * round);
    EXPECT_FALSE(weakened.IsAlive());
    EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Continued Damage"),
              4 - round);
  }

  combat.EndRound();
  EXPECT_EQ(first.GetHp(), first_hp - 12);
  EXPECT_EQ(second.GetHp(), second_hp - 12);
}

TEST(BuffCardsTest, EnergyPotionRaisesEnergyForFourRounds) {
  const auto pool = CardFactory::GetRewardPool(CardRarity::kRare);
  const Card* card = FindCard(pool, "Energy Potion");
  ASSERT_NE(card, nullptr);
  EXPECT_EQ(card->GetType(), CardType::kSpecial);
  EXPECT_EQ(card->GetCost(), 2);

  Player player("Knight", 100, kSeed);
  Goblin enemy(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  SilentSkillCombat combat(player, {&enemy, &empty, &empty, &empty});
  player.GetDeck().AddCard(*card);
  combat.StartBattle();

  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(combat.GetCurrentAp(), 1);
  EXPECT_EQ(combat.GetNextAp(), Combat::kDefaultApPerTurn + 1);
  EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Energy Potion"), 3);

  for (int round = 1; round <= 3; ++round) {
    combat.EndRound();
    EXPECT_EQ(combat.GetNextAp(), Combat::kDefaultApPerTurn + 1);
    EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Energy Potion"), 3 - round);
  }

  combat.EndRound();
  EXPECT_EQ(combat.GetNextAp(), Combat::kDefaultApPerTurn);
}

TEST(BuffCardsTest, HaloGrantsEnergyShieldAndHealingForFiveRounds) {
  const Card card = CardFactory::CreateHalo();
  EXPECT_EQ(card.GetName(), "Halo");
  EXPECT_EQ(card.GetRarity(), CardRarity::kEpic);
  EXPECT_EQ(card.GetType(), CardType::kSpecial);
  EXPECT_EQ(card.GetCost(), 3);
  EXPECT_EQ(card.GetPrice(), 120);
  EXPECT_EQ(card.GetEffectTargetTypes(),
            (std::vector<TargetType>{TargetType::kSelf, TargetType::kSelf,
                                     TargetType::kSelf, TargetType::kSelf}));

  Player player("Knight", 100, kSeed);
  player.TakeDamage(20);
  Goblin enemy(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  SilentSkillCombat combat(player, {&enemy, &empty, &empty, &empty});
  player.GetDeck().AddCard(card);
  combat.StartBattle();

  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(combat.GetCurrentAp(), 0);
  EXPECT_EQ(player.GetHp(), 85);
  EXPECT_EQ(player.GetShield(), 5);
  EXPECT_EQ(combat.GetNextAp(), Combat::kDefaultApPerTurn + 1);
  EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Halo"), 4);

  const int expected_hp[] = {90, 95, 100, 100};
  for (int round = 1; round <= 4; ++round) {
    combat.EndRound();
    EXPECT_EQ(player.GetHp(), expected_hp[round - 1]);
    EXPECT_EQ(player.GetShield(), 5);
    EXPECT_EQ(combat.GetNextAp(), Combat::kDefaultApPerTurn + 1);
    EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Halo"), 4 - round);
  }

  combat.EndRound();
  EXPECT_EQ(player.GetHp(), 100);
  EXPECT_EQ(player.GetShield(), 0);
  EXPECT_EQ(combat.GetNextAp(), Combat::kDefaultApPerTurn);
}

TEST_F(CombatBuffLoggingTest, LogsAdditionAndTriggersHealingInTheNextRound) {
  player_.TakeDamage(30);
  StartWithCard(CardFactory::CreateContinuedHealing());
  ASSERT_TRUE(combat_.UseCard(0, -1));
  EXPECT_EQ(player_.GetHp(), 70);
  EXPECT_EQ(combat_.GetBuff().GetRemainingRounds("Continued Healing"), 4);

  combat_.EndRound();

  EXPECT_EQ(player_.GetHp(), 73);
  EXPECT_EQ(combat_.GetBuff().GetRemainingRounds("Continued Healing"), 3);
  ASSERT_EQ(Entries().size(), 6u);
  EXPECT_EQ(Entries()[0].type, CombatLogEventType::kRoundStarted);
  EXPECT_EQ(Entries()[1].type, CombatLogEventType::kCardPlayed);
  ExpectBuffEvent(Entries()[2], CombatLogEventType::kBuffAdded,
                  "Continued Healing", 1, 4);
  EXPECT_EQ(Entries()[3].type, CombatLogEventType::kRoundStarted);
  EXPECT_EQ(Entries()[3].round_number, 2);
  ExpectBuffEvent(Entries()[4], CombatLogEventType::kBuffTriggered,
                  "Continued Healing", 2, 4);
  ExpectBuffChange(Entries()[5], CombatLogEventType::kHeal, "Continued Healing",
                   2, 3, CombatLogTarget::kPlayer);
}

TEST_F(CombatBuffLoggingTest, KeepsBuffNamesAndRegistrationOrderAcrossTicks) {
  player_.TakeDamage(20);
  player_.GetDeck().AddCard(CardFactory::CreateDefensePotion());
  StartWithCard(CardFactory::CreateContinuedHealing());
  ASSERT_TRUE(PlayCard("Continued Healing"));
  combat_.EndRound();
  ASSERT_TRUE(PlayCard("Defense Potion"));
  const auto begin = Entries().size();

  combat_.EndRound();

  EXPECT_EQ(player_.GetHp(), 86);
  EXPECT_EQ(player_.GetShield(), 4);
  ASSERT_EQ(Entries().size(), begin + 5);
  EXPECT_EQ(Entries()[begin].type, CombatLogEventType::kRoundStarted);
  EXPECT_EQ(Entries()[begin].round_number, 3);
  ExpectBuffEvent(Entries()[begin + 1], CombatLogEventType::kBuffTriggered,
                  "Continued Healing", 3, 3);
  ExpectBuffChange(Entries()[begin + 2], CombatLogEventType::kHeal,
                   "Continued Healing", 3, 3, CombatLogTarget::kPlayer);
  ExpectBuffEvent(Entries()[begin + 3], CombatLogEventType::kBuffTriggered,
                  "Defense Potion", 3, 5);
  ExpectBuffChange(Entries()[begin + 4], CombatLogEventType::kShieldGained,
                   "Defense Potion", 3, 4, CombatLogTarget::kPlayer);
}

TEST_F(CombatBuffLoggingTest,
       ContinuedDamageLogsEachSlotAndActualLethalDamage) {
  first_.TakeDamage(first_.GetHp() - 3);
  second_.TakeDamage(second_.GetHp() - 2);
  StartWithCard(CardFactory::CreateContinuedDamage());
  ASSERT_TRUE(combat_.UseCard(0, -1));

  combat_.EndRound();

  EXPECT_FALSE(first_.IsAlive());
  EXPECT_FALSE(second_.IsAlive());
  EXPECT_TRUE(combat_.IsOver());
  EXPECT_EQ(combat_.GetBuff().GetRemainingRounds("Continued Damage"), 2);
  ASSERT_EQ(Entries().size(), 9u);
  EXPECT_EQ(Entries()[3].type, CombatLogEventType::kRoundStarted);
  EXPECT_EQ(Entries()[3].round_number, 2);
  ExpectBuffEvent(Entries()[4], CombatLogEventType::kBuffTriggered,
                  "Continued Damage", 2, 3);
  ExpectBuffChange(Entries()[5], CombatLogEventType::kDamage,
                   "Continued Damage", 2, 3, CombatLogTarget::kEnemy, 0);
  ExpectBuffChange(Entries()[6], CombatLogEventType::kEnemyDefeated,
                   "Continued Damage", 2, 0, CombatLogTarget::kEnemy, 0);
  ExpectBuffChange(Entries()[7], CombatLogEventType::kDamage,
                   "Continued Damage", 2, 2, CombatLogTarget::kEnemy, 3);
  ExpectBuffChange(Entries()[8], CombatLogEventType::kEnemyDefeated,
                   "Continued Damage", 2, 0, CombatLogTarget::kEnemy, 3);
}

TEST_F(CombatBuffLoggingTest, LogsNoChangeTicksAndExpiresOnceAfterTheLastTick) {
  StartWithCard(CardFactory::CreateContinuedHealing());
  ASSERT_TRUE(combat_.UseCard(0, -1));
  for (int tick = 1; tick <= 4; ++tick) {
    combat_.EndRound();
    EXPECT_EQ(player_.GetHp(), 100);
    EXPECT_EQ(combat_.GetBuff().GetRemainingRounds("Continued Healing"),
              4 - tick);
  }
  combat_.EndRound();

  ASSERT_EQ(Entries().size(), 13u);
  for (std::size_t tick = 0; tick < 4; ++tick) {
    ExpectBuffEvent(Entries()[4 + 2 * tick], CombatLogEventType::kBuffTriggered,
                    "Continued Healing", static_cast<int>(tick) + 2,
                    4 - static_cast<int>(tick));
  }
  ExpectBuffEvent(Entries()[11], CombatLogEventType::kBuffExpired,
                  "Continued Healing", 5, 0);
  EXPECT_EQ(Entries()[12].type, CombatLogEventType::kRoundStarted);
  EXPECT_EQ(Entries()[12].round_number, 6);
}

TEST_F(CombatBuffLoggingTest, StackingLogsTotalDurationAndDelaysExpiry) {
  player_.GetDeck().AddCard(CardFactory::CreateContinuedHealing());
  StartWithCard(CardFactory::CreateContinuedHealing());
  ASSERT_TRUE(combat_.UseCard(0, -1));
  combat_.EndRound();
  ASSERT_TRUE(combat_.UseCard(0, -1));
  EXPECT_EQ(combat_.GetBuff().GetRemainingRounds("Continued Healing"), 7);

  for (int tick = 1; tick <= 7; ++tick) {
    combat_.EndRound();
    EXPECT_EQ(combat_.GetBuff().GetRemainingRounds("Continued Healing"),
              7 - tick);
    EXPECT_EQ(std::count_if(Entries().begin(), Entries().end(),
                            [](const CombatLogEntry& entry) {
                              return entry.type ==
                                     CombatLogEventType::kBuffExpired;
                            }),
              tick == 7 ? 1 : 0);
  }

  std::vector<CombatLogEntry> additions;
  for (const auto& entry : Entries()) {
    if (entry.type == CombatLogEventType::kBuffAdded) {
      additions.push_back(entry);
    }
  }
  ASSERT_EQ(additions.size(), 2u);
  ExpectBuffEvent(additions[0], CombatLogEventType::kBuffAdded,
                  "Continued Healing", 1, 4);
  ExpectBuffEvent(additions[1], CombatLogEventType::kBuffAdded,
                  "Continued Healing", 2, 7);
  ExpectBuffEvent(Entries().back(), CombatLogEventType::kBuffExpired,
                  "Continued Healing", 9, 0);
}

TEST_F(CombatBuffLoggingTest, LethalEnemyActionSkipsTheNextRoundAndBuffs) {
  player_.TakeDamage(96);
  Combat combat(player_, {&first_, &empty_, &empty_, &empty_});
  player_.GetDeck().AddCard(CardFactory::CreateContinuedHealing());
  combat.StartBattle();
  ASSERT_TRUE(combat.UseCard(0, -1));
  const int ap_before = combat.GetCurrentAp();

  combat.EndRound();
  combat.EndRound();

  EXPECT_FALSE(player_.IsAlive());
  EXPECT_EQ(combat.GetCurrentAp(), ap_before);
  EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Continued Healing"), 4);
  const auto& entries = combat.GetLog().GetEntries();
  ASSERT_EQ(entries.size(), 5u);
  EXPECT_EQ(entries[0].type, CombatLogEventType::kRoundStarted);
  EXPECT_EQ(entries[1].type, CombatLogEventType::kCardPlayed);
  EXPECT_EQ(entries[2].type, CombatLogEventType::kBuffAdded);
  EXPECT_EQ(entries[3].type, CombatLogEventType::kEnemyAction);
  EXPECT_EQ(entries[4].type, CombatLogEventType::kDamage);
  EXPECT_EQ(entries[4].amount, 4);
  for (const auto& entry : entries) {
    EXPECT_EQ(entry.round_number, 1);
  }
}
