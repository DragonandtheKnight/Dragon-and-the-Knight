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
