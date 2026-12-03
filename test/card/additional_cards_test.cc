#include <cstddef>
#include <memory>
#include <regex>
#include <string>
#include <vector>

#include "card/block_effect.h"
#include "card/card.h"
#include "card/card_factory.h"
#include "card/card_rarity.h"
#include "card/card_type.h"
#include "card/deck.h"
#include "card/effect_context.h"
#include "card/target_type.h"
#include "enemy/empty_enemy.h"
#include "enemy/goblin.h"
#include "gtest/gtest.h"
#include "player/player.h"

namespace {

void ExpectMetadata(const Card& card, const std::string& name,
                    CardRarity rarity, CardType type, int cost, int price,
                    int value, const std::vector<TargetType>& targets) {
  EXPECT_EQ(card.GetName(), name);
  EXPECT_EQ(card.GetRarity(), rarity);
  EXPECT_EQ(card.GetType(), type);
  EXPECT_EQ(card.GetCost(), cost);
  EXPECT_EQ(card.GetPrice(), price);
  EXPECT_EQ(card.GetValue(), value);
  ASSERT_EQ(card.GetEffectTargetTypes(), targets);
  for (std::size_t i = 0; i < targets.size(); ++i) {
    EXPECT_TRUE(card.EffectUsesExplicitTargeting(i));
  }
}

void ExpectDescription(const Card& card,
                       const std::vector<std::string>& patterns) {
  const std::string description = card.GetDescription();
  for (const std::string& pattern : patterns) {
    EXPECT_TRUE(
        std::regex_search(description, std::regex(pattern, std::regex::icase)))
        << description << " missing " << pattern;
  }
}

TEST(HealingDescriptionTest, CopiedGoldenAppleScalesBothHealsButNotShield) {
  const Card original = CardFactory::CreateGoldenApple();
  const Card copy = original;

  EXPECT_EQ(copy.GetDescription(85),
            "Gain 10 shield and heal 9 HP, then heal 4 HP each round for 3 "
            "rounds.");
  EXPECT_EQ(copy.GetDescription(),
            "Gain 10 shield and heal 10 HP, then heal 5 HP each round for 3 "
            "rounds.");
}

void ExpectSelectedEnemyDamage(const Card& card, int damage) {
  Player player("Knight", 30, 42);
  Goblin selected(3, 43), other(1, 44);
  selected.AddShield(3);
  EffectContext context;
  context.caster_player = &player;
  context.target_enemy = &selected;
  context.enemy_targets = {&selected, &other};

  card.ApplyEffect(context);

  EXPECT_EQ(selected.GetHp(), 50 - (damage - 3));
  EXPECT_EQ(selected.GetShield(), 0);
  EXPECT_EQ(other.GetHp(), 30);
  EXPECT_EQ(player.GetHp(), 30);
}

void ExpectGroupDamage(const Card& card, int damage, int shield) {
  Player player("Knight", 30, 42);
  player.AddShield(3);
  Goblin first(1, 43), second(1, 44), dead(1, 45);
  EmptyEnemy empty(0, 46);
  dead.TakeDamage(dead.GetHp());
  EffectContext damage_context;
  damage_context.caster_player = &player;
  damage_context.enemy_targets = {&first, nullptr, &dead,
                                  &empty, &second, &first};
  damage_context.player_targets = {&player};
  std::vector<EffectContext> contexts{damage_context};
  if (shield > 0) {
    EffectContext shield_context;
    shield_context.caster_player = &player;
    contexts.push_back(shield_context);
  }

  card.ApplyEffect(contexts);

  EXPECT_EQ(first.GetHp(), 30 - damage);
  EXPECT_EQ(second.GetHp(), 30 - damage);
  EXPECT_EQ(dead.GetHp(), 0);
  EXPECT_EQ(empty.GetHp(), 0);
  EXPECT_EQ(player.GetHp(), 30);
  EXPECT_EQ(player.GetShield(), 3 + shield);
}

using CardCreator = Card (*)();
constexpr CardCreator kAdditionalCardCreators[] = {
    CardFactory::CreateHeavyStrike, CardFactory::CreateRecovery,
    CardFactory::CreateGuard,       CardFactory::CreateShieldBash,
    CardFactory::CreateCleave,      CardFactory::CreateFirstAid,
    CardFactory::CreateFortress,    CardFactory::CreateExecution,
    CardFactory::CreateDragonsFury, CardFactory::CreateGoldenApple,
};

struct EffectOutcome {
  int player_hp;
  int player_shield;
  int target_hp;
  int other_hp;
};

EffectOutcome PlayCard(const Card& card) {
  Player player("Knight", 30, 42);
  player.TakeDamage(10);
  Goblin target(1, 43), other(1, 44);
  std::vector<EffectContext> contexts;
  for (TargetType type : card.GetEffectTargetTypes()) {
    EffectContext context;
    context.caster_player = &player;
    if (type == TargetType::kSingleEnemy) {
      context.target_enemy = &target;
    } else if (type == TargetType::kAllEnemies) {
      context.enemy_targets = {&target, &other};
    }
    contexts.push_back(context);
  }

  card.ApplyEffect(contexts);
  return {player.GetHp(), player.GetShield(), target.GetHp(), other.GetHp()};
}

void ExpectCardPreserved(const Card& actual, const Card& original) {
  SCOPED_TRACE(original.GetName());
  EXPECT_EQ(actual.GetDescription(), original.GetDescription());
  ExpectMetadata(actual, original.GetName(), original.GetRarity(),
                 original.GetType(), original.GetCost(), original.GetPrice(),
                 original.GetValue(), original.GetEffectTargetTypes());
  const EffectOutcome expected = PlayCard(original);
  const EffectOutcome result = PlayCard(actual);
  EXPECT_EQ(result.player_hp, expected.player_hp);
  EXPECT_EQ(result.player_shield, expected.player_shield);
  EXPECT_EQ(result.target_hp, expected.target_hp);
  EXPECT_EQ(result.other_hp, expected.other_hp);
}

}  // namespace

TEST(AdditionalCardTest, HeavyStrikeMetadata) {
  const Card card = CardFactory::CreateHeavyStrike();
  ExpectMetadata(card, "Heavy Strike", CardRarity::kCommon, CardType::kAttack,
                 2, 20, 18, {TargetType::kSingleEnemy});
  ExpectDescription(card,
                    {R"(\b18\b)", "damage", "(one|single|an?|target) enemy"});
}

TEST(AdditionalCardTest, RecoveryMetadata) {
  const Card card = CardFactory::CreateRecovery();
  ExpectMetadata(card, "Recovery", CardRarity::kCommon, CardType::kHeal, 1, 20,
                 8, {TargetType::kSelf});
  ExpectDescription(card, {R"(\b8\b)", "heal|restore|recover"});
}

TEST(AdditionalCardTest, GuardMetadata) {
  const Card card = CardFactory::CreateGuard();
  ExpectMetadata(card, "Guard", CardRarity::kCommon, CardType::kDefense, 2, 20,
                 28, {TargetType::kSelf});
  ExpectDescription(card, {R"(\b28\b)", "shield|block"});
}

TEST(AdditionalCardTest, ShieldBashMetadataAndEffectOrder) {
  const Card card = CardFactory::CreateShieldBash();
  ExpectMetadata(card, "Shield Bash", CardRarity::kCommon, CardType::kAttack, 2,
                 20, 10, {TargetType::kSingleEnemy, TargetType::kSelf});
  ExpectDescription(
      card,
      {R"(\b10\b[^.0-9]*damage|damage[^.0-9]*\b10\b)",
       R"(\b12\b[^.0-9]*shield|shield[^.0-9]*\b12\b|\b12\b[^.0-9]*block|block[^.0-9]*\b12\b)",
       "(one|single|an?|target) enemy"});
}

TEST(AdditionalCardTest, CleaveMetadata) {
  const Card card = CardFactory::CreateCleave();
  ExpectMetadata(card, "Cleave", CardRarity::kRare, CardType::kAttack, 2, 50,
                 10, {TargetType::kAllEnemies});
  ExpectDescription(card,
                    {R"(\b10\b)", "damage", "all enemies|(each|every) enemy"});
}

TEST(AdditionalCardTest, FirstAidMetadata) {
  const Card card = CardFactory::CreateFirstAid();
  ExpectMetadata(card, "First Aid", CardRarity::kRare, CardType::kHeal, 2, 50,
                 15, {TargetType::kSelf, TargetType::kSelf});
  ExpectDescription(
      card,
      {R"((heal|restore|recover)[^.0-9]*\b15\b|\b15\b[^.0-9]*(heal|restore|recover))",
       R"(\b5\b[^.0-9]*(shield|block)|(shield|block)[^.0-9]*\b5\b)"});
}

TEST(AdditionalCardTest, FortressMetadata) {
  const Card card = CardFactory::CreateFortress();
  ExpectMetadata(card, "Fortress", CardRarity::kEpic, CardType::kDefense, 3,
                 120, 50, {TargetType::kSelf});
  ExpectDescription(card, {R"(\b50\b)", "shield|block"});
}

TEST(AdditionalCardTest, ExecutionMetadata) {
  const Card card = CardFactory::CreateExecution();
  ExpectMetadata(card, "Execution", CardRarity::kEpic, CardType::kAttack, 3,
                 120, 34, {TargetType::kSingleEnemy});
  ExpectDescription(card,
                    {R"(\b34\b)", "damage", "(one|single|an?|target) enemy"});
}

TEST(AdditionalCardTest, DragonsFuryMetadataAndEffectOrder) {
  const Card card = CardFactory::CreateDragonsFury();
  ExpectMetadata(card, "Dragon's Fury", CardRarity::kEpic, CardType::kAttack, 5,
                 120, 26, {TargetType::kAllEnemies, TargetType::kSelf});
  ExpectDescription(
      card, {R"(\b26\b[^.0-9]*damage|damage[^.0-9]*\b26\b)",
             R"(\b20\b[^.0-9]*(shield|block)|(shield|block)[^.0-9]*\b20\b)",
             "all enemies|(each|every) enemy"});
}

TEST(AdditionalCardTest, GoldenAppleMetadataAndEffectOrder) {
  const Card card = CardFactory::CreateGoldenApple();
  ExpectMetadata(card, "Golden Apple", CardRarity::kVeryRare, CardType::kHeal,
                 2, 80, 10,
                 {TargetType::kSelf, TargetType::kSelf, TargetType::kSelf});
  ExpectDescription(
      card, {R"(\b10\b[^.0-9]*(shield|block)|(shield|block)[^.0-9]*\b10\b)",
             R"((heal|restore|recover)[^.0-9]*\b10\b|\b10\b[^.0-9]*(hp|heal))",
             R"(\b5\b[^.0-9]*(hp|heal))"});
}

TEST(AdditionalCardTest, HeavyStrikeUsesShieldFirstOnTheSelectedEnemy) {
  ExpectSelectedEnemyDamage(CardFactory::CreateHeavyStrike(), 18);
}

TEST(AdditionalCardTest, ExecutionUsesShieldFirstOnTheSelectedEnemy) {
  ExpectSelectedEnemyDamage(CardFactory::CreateExecution(), 34);
}

TEST(AdditionalCardTest, RecoveryHealsEightHp) {
  Player player("Knight", 30, 42);
  player.TakeDamage(10);
  EffectContext context;
  context.caster_player = &player;

  CardFactory::CreateRecovery().ApplyEffect(context);

  EXPECT_EQ(player.GetHp(), 28);
}

TEST(AdditionalCardTest, RecoveryCapsHealingAtMaximumHp) {
  Player player("Knight", 30, 42);
  player.TakeDamage(2);
  EffectContext context;
  context.caster_player = &player;

  CardFactory::CreateRecovery().ApplyEffect(context);

  EXPECT_EQ(player.GetHp(), 30);
}

TEST(AdditionalCardTest, RecoveryCannotReviveADeadCaster) {
  Player player("Knight", 30, 42);
  player.TakeDamage(30);
  EffectContext context;
  context.caster_player = &player;

  CardFactory::CreateRecovery().ApplyEffect(context);

  EXPECT_EQ(player.GetHp(), 0);
  EXPECT_FALSE(player.IsAlive());
}

TEST(AdditionalCardTest, GuardAddsTwentyEightShieldToExistingShield) {
  Player player("Knight", 30, 42);
  player.AddShield(3);
  EffectContext context;
  context.caster_player = &player;

  CardFactory::CreateGuard().ApplyEffect(context);

  EXPECT_EQ(player.GetShield(), 31);
}

TEST(AdditionalCardTest, FortressAddsFiftyShieldToExistingShield) {
  Player player("Knight", 30, 42);
  player.AddShield(3);
  EffectContext context;
  context.caster_player = &player;

  CardFactory::CreateFortress().ApplyEffect(context);

  EXPECT_EQ(player.GetShield(), 53);
}

TEST(AdditionalCardTest, ShieldBashDamagesItsTargetThenAddsShield) {
  Player player("Knight", 30, 42);
  player.AddShield(3);
  Goblin selected(1, 43), other(1, 44);
  selected.AddShield(2);
  std::vector<EffectContext> contexts(2);
  contexts[0].caster_player = &player;
  contexts[0].target_enemy = &selected;
  contexts[1].caster_player = &player;

  CardFactory::CreateShieldBash().ApplyEffect(contexts);

  EXPECT_EQ(selected.GetHp(), 22);
  EXPECT_EQ(selected.GetShield(), 0);
  EXPECT_EQ(other.GetHp(), 30);
  EXPECT_EQ(player.GetShield(), 15);
}

TEST(AdditionalCardTest, ShieldBashStillGrantsShieldAfterKillingTheTarget) {
  Player player("Knight", 30, 42);
  Goblin target(1, 43);
  target.TakeDamage(25);
  std::vector<EffectContext> contexts(2);
  contexts[0].caster_player = &player;
  contexts[0].target_enemy = &target;
  contexts[1].caster_player = &player;

  CardFactory::CreateShieldBash().ApplyEffect(contexts);

  EXPECT_EQ(target.GetHp(), 0);
  EXPECT_FALSE(target.IsAlive());
  EXPECT_EQ(player.GetShield(), 12);
}

TEST(AdditionalCardTest, CleaveDamagesEachLivingEnemyOnce) {
  ExpectGroupDamage(CardFactory::CreateCleave(), 10, 0);
}

TEST(AdditionalCardTest, FirstAidHealsBeforeShielding) {
  Player heal_target("Heal target", 30, 42),
      shield_target("Shield target", 30, 43);
  heal_target.TakeDamage(20);
  shield_target.TakeDamage(10);
  std::vector<EffectContext> contexts(2);
  // Distinct self targets make the order of the two effects observable.
  contexts[0].caster_player = &heal_target;
  contexts[1].caster_player = &shield_target;

  CardFactory::CreateFirstAid().ApplyEffect(contexts);

  EXPECT_EQ(heal_target.GetHp(), 25);
  EXPECT_EQ(heal_target.GetShield(), 0);
  EXPECT_EQ(shield_target.GetHp(), 20);
  EXPECT_EQ(shield_target.GetShield(), 5);
}

TEST(AdditionalCardTest, FirstAidStillGrantsShieldWhenHealingReachesMaximumHp) {
  Player player("Knight", 30, 42);
  player.TakeDamage(2);
  std::vector<EffectContext> contexts(2);
  contexts[0].caster_player = &player;
  contexts[1].caster_player = &player;

  CardFactory::CreateFirstAid().ApplyEffect(contexts);

  EXPECT_EQ(player.GetHp(), 30);
  EXPECT_EQ(player.GetShield(), 5);
}

TEST(AdditionalCardTest, DragonsFuryDamagesEachLivingEnemyOnceAndGrantsShield) {
  ExpectGroupDamage(CardFactory::CreateDragonsFury(), 26, 20);
}

TEST(AdditionalCardDeckTest, CopiesAndFactoryCallsOwnIndependentEffects) {
  for (CardCreator create : kAdditionalCardCreators) {
    Card edited = create();
    const Card independent = create();
    const Card copied_card(edited);
    edited.AddEffect(std::make_unique<BlockEffect>(1, TargetType::kSelf));

    EXPECT_EQ(edited.GetEffectTargetTypes().size(),
              independent.GetEffectTargetTypes().size() + 1);
    ExpectCardPreserved(copied_card, independent);
  }
}

TEST(AdditionalCardDeckTest, DuplicateCardsRetainEffectsThroughDrawAndRecycle) {
  for (CardCreator create : kAdditionalCardCreators) {
    const Card original = create();
    SCOPED_TRACE(original.GetName());
    Deck deck(42);
    deck.AddCard(original);
    deck.AddCard(original);
    ASSERT_EQ(deck.GetCards().size(), 2u);
    deck.StartBattle();
    deck.Draw(2);
    ASSERT_EQ(deck.GetHand().size(), 2u);
    for (const Card& card : deck.GetHand()) {
      ExpectCardPreserved(card, original);
    }

    ASSERT_TRUE(deck.DiscardPlayedCard(0));
    deck.DiscardHand();
    EXPECT_TRUE(deck.GetHand().empty());
    deck.Draw(2);

    ASSERT_EQ(deck.GetHand().size(), 2u);
    for (const Card& card : deck.GetHand()) {
      ExpectCardPreserved(card, original);
    }
  }
}
