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

TEST(BuffCardsTest, ContinuedHealingMetadataAndTargets) {
  const Card card = CardFactory::CreateContinuedHealing();
  EXPECT_EQ(card.GetName(), "Continued Healing");
  EXPECT_FALSE(card.GetDescription().empty());
  EXPECT_EQ(card.GetRarity(), CardRarity::kRare);
  EXPECT_EQ(card.GetType(), CardType::kHeal);
  EXPECT_EQ(card.GetCost(), 2);
  EXPECT_EQ(card.GetPrice(), 50);
  EXPECT_EQ(card.GetEffectTargetTypes(),
            (std::vector<TargetType>{TargetType::kSelf}));
}

TEST(BuffCardsTest, ContinuedHealingHealsThreeHpForFourRounds) {
  Player player("Knight", 100, kSeed);
  player.TakeDamage(30);
  Goblin enemy(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  SilentSkillCombat combat(player, {&enemy, &empty, &empty, &empty});

  player.GetDeck().AddCard(CardFactory::CreateContinuedHealing());
  combat.StartBattle();

  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(combat.GetCurrentAp(), 1);
  EXPECT_EQ(player.GetHp(), 70);
  EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Continued Healing"), 4);

  for (int round = 1; round <= 4; ++round) {
    combat.EndRound();
    EXPECT_EQ(player.GetHp(), 70 + 3 * round);
    EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Continued Healing"),
              4 - round);
  }

  combat.EndRound();
  EXPECT_EQ(player.GetHp(), 82);
  EXPECT_TRUE(combat.GetBuff().GetBuffs().empty());
}

TEST(BuffCardsTest, DefensePotionGrantsFourShieldForFiveRounds) {
  const auto pool = CardFactory::GetRewardPool(CardRarity::kRare);
  const Card* card = FindCard(pool, "Defense Potion");
  ASSERT_NE(card, nullptr);
  EXPECT_EQ(card->GetType(), CardType::kDefense);

  Player player("Knight", 100, kSeed);
  Goblin enemy(1, kSeed);
  EmptyEnemy empty(0, kSeed + 1);
  SilentSkillCombat combat(player, {&enemy, &empty, &empty, &empty});
  player.GetDeck().AddCard(*card);
  combat.StartBattle();

  ASSERT_TRUE(combat.UseCard(0, -1));
  EXPECT_EQ(combat.GetCurrentAp(), 1);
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

TEST(BuffCardsTest, ContinuedDamageHitsAllLivingEnemiesForThreeRounds) {
  const auto pool = CardFactory::GetRewardPool(CardRarity::kRare);
  const Card* card = FindCard(pool, "Continued Damage");
  ASSERT_NE(card, nullptr);
  EXPECT_EQ(card->GetType(), CardType::kAttack);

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
  EXPECT_EQ(combat.GetCurrentAp(), 1);
  EXPECT_EQ(first.GetHp(), first_hp);
  EXPECT_EQ(second.GetHp(), second_hp);
  EXPECT_EQ(weakened.GetHp(), 2);
  EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Continued Damage"), 3);

  for (int round = 1; round <= 3; ++round) {
    combat.EndRound();
    EXPECT_EQ(first.GetHp(), first_hp - 3 * round);
    EXPECT_EQ(second.GetHp(), second_hp - 3 * round);
    EXPECT_FALSE(weakened.IsAlive());
    EXPECT_EQ(combat.GetBuff().GetRemainingRounds("Continued Damage"),
              3 - round);
  }

  combat.EndRound();
  EXPECT_EQ(first.GetHp(), first_hp - 9);
  EXPECT_EQ(second.GetHp(), second_hp - 9);
}
