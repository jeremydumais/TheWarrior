#include "spell.hpp"
#include <gtest/gtest.h>
#include <stdexcept>

using namespace std;
using namespace thewarrior::models;

SpellCreationInfo makeSpellInfo() {
    return {.id = "SPL001",
            .name = "Healing Light",
            .textureName = "SpellTex",
            .textureIndex = 2,
            .description = "Restores health",
            .requiredLevel = 3,
            .effectType = SpellEffectType::HealthRestoration,
            .mpCost = 5,
            .magnitude = 12,
            .durationInTurn = 2,
            .soundEffectFilename = "heal.wav",
            .visualEffectId = "heal-light",
            .usageContext = SpellUsageContext::BattleAndExploration};
}

TEST(Spell, SerializationConstructorInitializesStringAndTextureFields) {
    const Spell spell;

    EXPECT_EQ("tmp999", spell.getId());
    EXPECT_EQ("<temp spell>", spell.getName());
    EXPECT_EQ("tmp", spell.getDescription());
    EXPECT_TRUE(spell.getSoundEffectFilename().empty());
    EXPECT_TRUE(spell.getVisualEffectId().empty());
    EXPECT_EQ("tmp", spell.getTextureName());
    EXPECT_EQ(0, spell.getTextureIndex());
}

TEST(Spell, ConstructorCopiesCreationInfo) {
    const Spell spell(makeSpellInfo());

    EXPECT_EQ("SPL001", spell.getId());
    EXPECT_EQ("Healing Light", spell.getName());
    EXPECT_EQ("SpellTex", spell.getTextureName());
    EXPECT_EQ(2, spell.getTextureIndex());
    EXPECT_EQ("Restores health", spell.getDescription());
    EXPECT_EQ("heal.wav", spell.getSoundEffectFilename());
    EXPECT_EQ("heal-light", spell.getVisualEffectId());
    EXPECT_EQ(3U, spell.getRequiredLevel());
    EXPECT_EQ(SpellEffectType::HealthRestoration, spell.getEffectType());
    EXPECT_EQ(5, spell.getMpCost());
    EXPECT_EQ(12, spell.getMagnitude());
    EXPECT_EQ(2U, spell.getDurationInTurn());
    EXPECT_EQ(SpellUsageContext::BattleAndExploration, spell.getUsageContext());
}

TEST(Spell, ConstructorAcceptsZeroMpCostAndMagnitude) {
    SpellCreationInfo info = makeSpellInfo();
    info.mpCost = 0;
    info.magnitude = 0;

    const Spell spell(info);

    EXPECT_EQ(0, spell.getMpCost());
    EXPECT_EQ(0, spell.getMagnitude());
}

TEST(Spell, ConstructorRejectsDirectDamageAvailableInExploration) {
    auto info = makeSpellInfo();
    info.effectType = SpellEffectType::DirectDamage;
    EXPECT_THROW(Spell{info}, std::invalid_argument);
}

TEST(Spell, ConstructorRejectsTemporaryDefenseAvailableInExploration) {
    auto info = makeSpellInfo();
    info.effectType = SpellEffectType::TemporaryDefense;
    EXPECT_THROW(Spell{info}, std::invalid_argument);
}

TEST(Spell, ConstructorAllowsHealingAvailableInExploration) {
    auto info = makeSpellInfo();
    info.effectType = SpellEffectType::HealthRestoration;
    info.usageContext = SpellUsageContext::BattleAndExploration;
    EXPECT_NO_THROW(Spell{info});
}

TEST(Spell, EffectSetterRejectsRestrictedEffectsWhenExplorationIsEnabled) {
    auto directDamageInfo = makeSpellInfo();
    directDamageInfo.effectType = SpellEffectType::DirectDamage;
    directDamageInfo.usageContext = SpellUsageContext::BattleOnly;
    Spell directDamageSpell(directDamageInfo);
    EXPECT_THROW(directDamageSpell.setUsageContext(SpellUsageContext::BattleAndExploration), std::invalid_argument);
    EXPECT_EQ(SpellUsageContext::BattleOnly, directDamageSpell.getUsageContext());

    auto temporaryDefenseInfo = makeSpellInfo();
    Spell temporaryDefenseSpell(temporaryDefenseInfo);
    temporaryDefenseSpell.setUsageContext(SpellUsageContext::BattleOnly);
    temporaryDefenseSpell.setEffectType(SpellEffectType::TemporaryDefense);
    EXPECT_THROW(temporaryDefenseSpell.setUsageContext(SpellUsageContext::BattleAndExploration), std::invalid_argument);
    EXPECT_EQ(SpellUsageContext::BattleOnly, temporaryDefenseSpell.getUsageContext());
}

TEST(Spell, ConstructorRejectsNegativeMpCost) {
    SpellCreationInfo info = makeSpellInfo();
    info.mpCost = -1;

    EXPECT_THROW(Spell{info}, std::invalid_argument);
}

TEST(Spell, ConstructorRejectsNegativeMagnitude) {
    SpellCreationInfo info = makeSpellInfo();
    info.magnitude = -1;

    EXPECT_THROW(Spell{info}, std::invalid_argument);
}

TEST(Spell, ConstructorRejectsEmptyId) {
    SpellCreationInfo info = makeSpellInfo();
    info.id = "   ";
    EXPECT_THROW(Spell{info}, std::invalid_argument);
}

TEST(Spell, ConstructorRejectsIdWithInvalidLength) {
    SpellCreationInfo info = makeSpellInfo();
    info.id = "short";
    EXPECT_THROW(Spell{info}, std::invalid_argument);
}

TEST(Spell, ConstructorRejectsEmptyName) {
    SpellCreationInfo info = makeSpellInfo();
    info.name = "  ";
    EXPECT_THROW(Spell{info}, std::invalid_argument);
}

TEST(Spell, ConstructorRejectsEmptyDescription) {
    SpellCreationInfo info = makeSpellInfo();
    info.description = "  ";
    EXPECT_THROW(Spell{info}, std::invalid_argument);
}

TEST(Spell, SettersUpdateAllFields) {
    Spell spell(makeSpellInfo());

    spell.setId("SPL002");
    spell.setName("Strong Heal");
    spell.setTextureName("HealingTex");
    spell.setTextureIndex(0);
    spell.setDescription("Restores more health");
    spell.setRequiredLevel(4);
    spell.setUsageContext(SpellUsageContext::BattleOnly);
    spell.setEffectType(SpellEffectType::TemporaryDefense);
    spell.setMpCost(8);
    spell.setMagnitude(20);
    spell.setDurationInTurn(3);
    spell.setUsageContext(SpellUsageContext::BattleOnly);

    EXPECT_EQ("SPL002", spell.getId());
    EXPECT_EQ("Strong Heal", spell.getName());
    EXPECT_EQ("HealingTex", spell.getTextureName());
    EXPECT_EQ(0, spell.getTextureIndex());
    EXPECT_EQ("Restores more health", spell.getDescription());
    EXPECT_EQ(4U, spell.getRequiredLevel());
    EXPECT_EQ(SpellEffectType::TemporaryDefense, spell.getEffectType());
    EXPECT_EQ(8, spell.getMpCost());
    EXPECT_EQ(20, spell.getMagnitude());
    EXPECT_EQ(3U, spell.getDurationInTurn());
    EXPECT_EQ(SpellUsageContext::BattleOnly, spell.getUsageContext());
}

TEST(Spell, SetMpCostRejectsNegativeValueWithoutChangingCurrentValue) {
    Spell spell(makeSpellInfo());

    EXPECT_THROW(spell.setMpCost(-1), std::invalid_argument);
    EXPECT_EQ(5, spell.getMpCost());
}

TEST(Spell, SetMagnitudeRejectsNegativeValueWithoutChangingCurrentValue) {
    Spell spell(makeSpellInfo());

    EXPECT_THROW(spell.setMagnitude(-1), std::invalid_argument);
    EXPECT_EQ(12, spell.getMagnitude());
}

TEST(Spell, SetIdRejectsInvalidValuesWithoutChangingCurrentValue) {
    Spell spell(makeSpellInfo());

    EXPECT_THROW(spell.setId("  "), std::invalid_argument);
    EXPECT_EQ("SPL001", spell.getId());
    EXPECT_THROW(spell.setId("short"), std::invalid_argument);
    EXPECT_EQ("SPL001", spell.getId());
}

TEST(Spell, SetNameRejectsEmptyValueWithoutChangingCurrentValue) {
    Spell spell(makeSpellInfo());

    EXPECT_THROW(spell.setName("  "), std::invalid_argument);
    EXPECT_EQ("Healing Light", spell.getName());
}

TEST(Spell, SetDescriptionRejectsEmptyValueWithoutChangingCurrentValue) {
    Spell spell(makeSpellInfo());

    EXPECT_THROW(spell.setDescription("  "), std::invalid_argument);
    EXPECT_EQ("Restores health", spell.getDescription());
}

TEST(Spell, ConstructorRejectsBlankTextureName) {
    auto info = makeSpellInfo();
    info.textureName = "  ";
    EXPECT_THROW(Spell{info}, std::invalid_argument);
}

TEST(Spell, ConstructorRejectsNegativeTextureIndex) {
    auto info = makeSpellInfo();
    info.textureIndex = -1;
    EXPECT_THROW(Spell{info}, std::invalid_argument);
}

TEST(Spell, InvalidTextureSettersPreserveCurrentValues) {
    Spell spell(makeSpellInfo());

    EXPECT_THROW(spell.setTextureName("  "), std::invalid_argument);
    EXPECT_EQ("SpellTex", spell.getTextureName());
    EXPECT_THROW(spell.setTextureIndex(-1), std::invalid_argument);
    EXPECT_EQ(2, spell.getTextureIndex());
}

TEST(Spell, EffectSettersCanSetAndClearValues) {
    Spell spell(makeSpellInfo());
    spell.setSoundEffectFilename("thunder.wav");
    spell.setVisualdEffectId("lightning");

    EXPECT_EQ("thunder.wav", spell.getSoundEffectFilename());
    EXPECT_EQ("lightning", spell.getVisualEffectId());

    spell.setSoundEffectFilename("");
    spell.setVisualdEffectId("");
    EXPECT_TRUE(spell.getSoundEffectFilename().empty());
    EXPECT_TRUE(spell.getVisualEffectId().empty());
}
