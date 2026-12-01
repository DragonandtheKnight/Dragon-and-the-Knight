#include <algorithm>
#include <cstdint>
#include <vector>

#include "card/card.h"
#include "card/card_factory.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "card/target_type.h"
#include "combat/combat.h"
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
