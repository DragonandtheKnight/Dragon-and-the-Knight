#include "combat/enemy_skill_cards.h"

#include <memory>
#include <string>
#include <utility>

#include "card/card.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "combat/skill_cards/damage_player_effect.h"
#include "combat/skill_cards/heal_enemies_effect.h"
#include "combat/skill_cards/heal_target_effect.h"
#include "combat/skill_cards/shield_max_hp_enemy_effect.h"
#include "combat/skill_cards/shield_target_effect.h"
#include "enemy/enemy_skill.h"

static Card MakeCard(const std::string& name, const std::string& description,
                     CardRarity rarity, CardType type, int value,
                     std::unique_ptr<CardEffect> effect) {
  Card card(name, description, rarity, type, 0, value);
  card.AddEffect(std::move(effect));
  return card;
}

const Card* GetEnemySkillCard(EnemySkill skill) {
  switch (skill) {
      // ------------------------------slime---------------------------------
    case EnemySkill::kSlimeSlapLv1: {
      static const Card card = MakeCard(
          "Slime slap", "Deals 2 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 2, std::make_unique<DamagePlayerEffect>(2));
      return &card;
    }
    case EnemySkill::kSlimeHealLv1: {
      static const Card card = MakeCard(
          "Slime heal", "Heals the casting slime for 5.", CardRarity::kCommon,
          CardType::kHeal, 5, std::make_unique<HealTargetEffect>(5));
      return &card;
    }
    case EnemySkill::kSlimeSlapLv2: {
      static const Card card = MakeCard(
          "Slime slap", "Deals 3 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 3, std::make_unique<DamagePlayerEffect>(3));
      return &card;
    }
    case EnemySkill::kSlimeHealLv2: {
      static const Card card = MakeCard(
          "Slime heal", "Heals the casting slime for 8.", CardRarity::kCommon,
          CardType::kHeal, 8, std::make_unique<HealTargetEffect>(8));
      return &card;
    }
    case EnemySkill::kSlimeSlapLv3: {
      static const Card card = MakeCard(
          "Slime slap", "Deals 5 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 5, std::make_unique<DamagePlayerEffect>(5));
      return &card;
    }
    case EnemySkill::kSlimeHealLv3: {
      static const Card card = MakeCard(
          "Slime heal", "Heals the casting slime for 12.", CardRarity::kCommon,
          CardType::kHeal, 12, std::make_unique<HealTargetEffect>(12));
      return &card;
    }
      // ------------------------------goblin---------------------------------
    case EnemySkill::kGoblinHitLv1: {
      static const Card card = MakeCard(
          "Goblin hit", "Deals 3 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 3, std::make_unique<DamagePlayerEffect>(3));
      return &card;
    }
    case EnemySkill::kGoblinHitLv2: {
      static const Card card = MakeCard(
          "Goblin hit", "Deals 5 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 5, std::make_unique<DamagePlayerEffect>(5));
      return &card;
    }
    case EnemySkill::kGoblinHardSlamLv2: {
      static const Card card =
          MakeCard("Goblin hard slam", "Deals 7 damage to the player.",
                   CardRarity::kCommon, CardType::kAttack, 7,
                   std::make_unique<DamagePlayerEffect>(7));
      return &card;
    }
    case EnemySkill::kGoblinHitLv3: {
      static const Card card = MakeCard(
          "Goblin hit", "Deals 7 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 7, std::make_unique<DamagePlayerEffect>(7));
      return &card;
    }
    case EnemySkill::kGoblinHardSlamLv3: {
      static const Card card =
          MakeCard("Goblin hard slam", "Deals 11 damage to the player.",
                   CardRarity::kCommon, CardType::kAttack, 11,
                   std::make_unique<DamagePlayerEffect>(11));
      return &card;
    }
    case EnemySkill::kGoblinDashLv3: {
      static const Card card =
          MakeCard("Goblin dash",
                   "Gives the caster 15 shield, next move would deal 13 dmg",
                   CardRarity::kCommon, CardType::kDefense, 15,
                   std::make_unique<ShieldTargetEffect>(15));
      return &card;
    }
    case EnemySkill::kGoblinDashAttackLv3: {
      static const Card card =
          MakeCard("Goblin dash attack", "Deals 13 damage to the player.",
                   CardRarity::kCommon, CardType::kAttack, 13,
                   std::make_unique<DamagePlayerEffect>(13));
      return &card;
    }
      // ------------------------------shaman---------------------------------
    case EnemySkill::kShamanCurseLv1: {
      static const Card card = MakeCard(
          "Shaman curse", "Deals 3 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 3, std::make_unique<DamagePlayerEffect>(3));
      return &card;
    }
    case EnemySkill::kShamanHealAllLv1: {
      static const Card card = MakeCard(
          "Shaman heal all", "Heals every enemy for 10% of its max health.",
          CardRarity::kCommon, CardType::kHeal, 10,
          std::make_unique<HealEnemiesEffect>(10));
      return &card;
    }
    case EnemySkill::kShamanCurseLv2: {
      static const Card card = MakeCard(
          "Shaman curse", "Deals 5 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 5, std::make_unique<DamagePlayerEffect>(5));
      return &card;
    }
    case EnemySkill::kShamanHealAllLv2: {
      static const Card card = MakeCard(
          "Shaman heal all", "Heals every enemy for 15% of its max health.",
          CardRarity::kCommon, CardType::kHeal, 15,
          std::make_unique<HealEnemiesEffect>(15));
      return &card;
    }
    case EnemySkill::kShamanGiveShieldLv2: {
      static const Card card = MakeCard(
          "Shaman give shield", "Gives the healthiest enemy 12 shield.",
          CardRarity::kCommon, CardType::kDefense, 12,
          std::make_unique<ShieldMaxHpEnemyEffect>(12));
      return &card;
    }
    case EnemySkill::kShamanCurseLv3: {
      static const Card card = MakeCard(
          "Shaman curse", "Deals 7 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 7, std::make_unique<DamagePlayerEffect>(7));
      return &card;
    }
    case EnemySkill::kShamanHealAllLv3: {
      static const Card card = MakeCard(
          "Shaman heal all", "Heals every enemy for 20% of its max health.",
          CardRarity::kCommon, CardType::kHeal, 20,
          std::make_unique<HealEnemiesEffect>(20));
      return &card;
    }
    case EnemySkill::kShamanGiveShieldLv3: {
      static const Card card = MakeCard(
          "Shaman give shield", "Gives the healthiest enemy 16 shield.",
          CardRarity::kCommon, CardType::kDefense, 16,
          std::make_unique<ShieldMaxHpEnemyEffect>(16));
      return &card;
    }
    case EnemySkill::kShamanHealSelfLv3: {
      static const Card card =
          MakeCard("Shaman heal self", "Heals the casting shaman for 10.",
                   CardRarity::kCommon, CardType::kHeal, 10,
                   std::make_unique<HealTargetEffect>(10));
      return &card;
    }
    // ------------------------------giant---------------------------------
    case EnemySkill::kGiantSlamLv1: {
      static const Card card = MakeCard(
          "Giant slam", "Deals 5 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 5, std::make_unique<DamagePlayerEffect>(5));
      return &card;
    }
    case EnemySkill::kGiantDefendLv1: {
      static const Card card = MakeCard(
          "Giant defend", "Gives the caster 12 shield.", CardRarity::kCommon,
          CardType::kDefense, 12, std::make_unique<ShieldTargetEffect>(12));
      return &card;
    }
    case EnemySkill::kGiantSlamLv2: {
      static const Card card = MakeCard(
          "Giant slam", "Deals 7 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 7, std::make_unique<DamagePlayerEffect>(7));
      return &card;
    }
    case EnemySkill::kGiantDefendLv2: {
      static const Card card = MakeCard(
          "Giant defend", "Gives the caster 16 shield.", CardRarity::kCommon,
          CardType::kDefense, 16, std::make_unique<ShieldTargetEffect>(16));
      return &card;
    }
    case EnemySkill::kGiantChargeLv2: {
      static const Card card = MakeCard(
          "Giant charge", "Deals 10 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 10, std::make_unique<DamagePlayerEffect>(10));
      return &card;
    }
    case EnemySkill::kGiantSlamLv3: {
      static const Card card = MakeCard(
          "Giant slam", "Deals 10 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 10, std::make_unique<DamagePlayerEffect>(10));
      return &card;
    }
    case EnemySkill::kGiantDefendLv3: {
      static const Card card = MakeCard(
          "Giant defend", "Gives the caster 20 shield.", CardRarity::kCommon,
          CardType::kDefense, 20, std::make_unique<ShieldTargetEffect>(20));
      return &card;
    }
    case EnemySkill::kGiantSuperChargeLv3: {
      static const Card card("Giant super charge",
                             "Charges up: next move deals 20 damage.",
                             CardRarity::kCommon, CardType::kSpecial, 0, 0);
      return &card;
    }
    case EnemySkill::kGiantSuperChargeHitLv3: {
      static const Card card =
          MakeCard("Giant super charge hit", "Deals 20 damage to the player.",
                   CardRarity::kCommon, CardType::kAttack, 20,
                   std::make_unique<DamagePlayerEffect>(20));
      return &card;
    }
      // ------------------------------dragon---------------------------------
    case EnemySkill::kDragonClawLv1: {
      static const Card card = MakeCard(
          "Dragon claw", "Deals 6 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 6, std::make_unique<DamagePlayerEffect>(6));
      return &card;
    }
    case EnemySkill::kDragonBreathLv1: {
      static const Card card =
          MakeCard("Dragon breath", "Deals 8 damage to the player.",
                   CardRarity::kCommon, CardType::kAttack, 8,
                   std::make_unique<DamagePlayerEffect>(8));
      return &card;
    }
    case EnemySkill::kDragonClawLv2: {
      static const Card card = MakeCard(
          "Dragon claw", "Deals 8 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 8, std::make_unique<DamagePlayerEffect>(8));
      return &card;
    }
    case EnemySkill::kDragonBreathLv2: {
      static const Card card =
          MakeCard("Dragon breath", "Deals 11 damage to the player.",
                   CardRarity::kCommon, CardType::kAttack, 11,
                   std::make_unique<DamagePlayerEffect>(11));
      return &card;
    }
    case EnemySkill::kDragonFlyLv2: {
      static const Card card = MakeCard(
          "Dragon fly",
          "Flies up and gets a 999 shield and prepare for a drop slam.",
          CardRarity::kCommon, CardType::kDefense, 999,
          std::make_unique<ShieldTargetEffect>(999));
      return &card;
    }
    case EnemySkill::kDragonDropSlamLv2: {
      static const Card card =
          MakeCard("Dragon drop slam", "Deals 15 damage to the player.",
                   CardRarity::kCommon, CardType::kAttack, 15,
                   std::make_unique<DamagePlayerEffect>(15));
      return &card;
    }
    case EnemySkill::kDragonClawLv3: {
      static const Card card = MakeCard(
          "Dragon claw", "Deals 11 damage to the player.", CardRarity::kCommon,
          CardType::kAttack, 11, std::make_unique<DamagePlayerEffect>(11));
      return &card;
    }
    case EnemySkill::kDragonBreathLv3: {
      static const Card card =
          MakeCard("Dragon breath", "Deals 14 damage to the player.",
                   CardRarity::kCommon, CardType::kAttack, 14,
                   std::make_unique<DamagePlayerEffect>(14));
      return &card;
    }
    case EnemySkill::kDragonFlyLv3: {
      static const Card card = MakeCard(
          "Dragon fly",
          "Flies up and gets a 999 shield and prepare for a drop slam.",
          CardRarity::kCommon, CardType::kDefense, 999,
          std::make_unique<ShieldTargetEffect>(999));
      return &card;
    }
    case EnemySkill::kDragonDropSlamLv3: {
      static const Card card =
          MakeCard("Dragon drop slam", "Deals 21 damage to the player.",
                   CardRarity::kCommon, CardType::kAttack, 21,
                   std::make_unique<DamagePlayerEffect>(21));
      return &card;
    }
    case EnemySkill::kDragonRoarLv3: {
      static const Card card =
          MakeCard("Dragon roar", "Heals the casting dragon for 75.",
                   CardRarity::kCommon, CardType::kHeal, 75,
                   std::make_unique<HealTargetEffect>(75));
      return &card;
    }
    case EnemySkill::kAlreadyDead: {
      return nullptr;
    }
  }
  return nullptr;
}
