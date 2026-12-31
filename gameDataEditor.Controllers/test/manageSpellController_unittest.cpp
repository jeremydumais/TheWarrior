#include "manageSpellController.hpp"
#include <gtest/gtest.h>
#include <memory>

using namespace gamedataeditor::controllers;
using namespace thewarrior::models;

namespace {

std::unique_ptr<SpellDTO> makeSpellDTO(const std::string &id = "spl001",
                                       const std::string &name = "Fire Bolt") {
    auto spell = std::make_unique<SpellDTO>();
    spell->id = id;
    spell->name = name;
    spell->textureName = "SpellTex";
    spell->textureIndex = 2;
    spell->description = "Spell description";
    spell->requiredLevel = 3;
    spell->effectType = SpellEffectType::DirectDamage;
    spell->mpCost = 5;
    spell->magnitude = 12;
    spell->durationInTurn = 0;
    spell->soundEffectFilename = "fire.wav";
    spell->visualEffectId = "fire-burst";
    spell->usageContext = SpellUsageContext::BattleOnly;
    return spell;
}

std::shared_ptr<SpellStore> makeStoreWithSpell() {
    auto store = std::make_shared<SpellStore>();
    ManageSpellController controller("resources", store, std::nullopt);
    EXPECT_TRUE(controller.addSpell(makeSpellDTO()));
    return store;
}

}  // namespace

TEST(ManageSpellController, ConstructionAndAccessorsExposeCreateModeAndStoreData) {
    auto store = std::make_shared<SpellStore>();
    ManageSpellController controller("resources", store, std::nullopt);

    EXPECT_FALSE(controller.isInEditMode());
    EXPECT_FALSE(controller.getSpellIdToEdit().has_value());
    EXPECT_TRUE(controller.getLastError().empty());
    EXPECT_EQ("resources", controller.getResourcesPath());
    EXPECT_EQ(&store->getTextureContainer(), &controller.getTextureContainer());
}

TEST(ManageSpellController, ConstructionWithSpellIdEnablesEditMode) {
    auto store = std::make_shared<SpellStore>();
    ManageSpellController controller("resources", store, "spl001");

    EXPECT_TRUE(controller.isInEditMode());
    ASSERT_TRUE(controller.getSpellIdToEdit().has_value());
    EXPECT_EQ("spl001", controller.getSpellIdToEdit().value());
}

TEST(ManageSpellController, GetSpellReturnsEverySpellFieldOrNullWhenMissing) {
    auto store = makeStoreWithSpell();
    ManageSpellController controller("resources", store, std::nullopt);

    const auto spell = controller.getSpell("SPL001");
    ASSERT_NE(nullptr, spell);
    EXPECT_EQ("spl001", spell->id);
    EXPECT_EQ("Fire Bolt", spell->name);
    EXPECT_EQ("SpellTex", spell->textureName);
    EXPECT_EQ(2, spell->textureIndex);
    EXPECT_EQ("Spell description", spell->description);
    EXPECT_EQ(3U, spell->requiredLevel);
    EXPECT_EQ(SpellEffectType::DirectDamage, spell->effectType);
    EXPECT_EQ(5, spell->mpCost);
    EXPECT_EQ(12, spell->magnitude);
    EXPECT_EQ(0U, spell->durationInTurn);
    EXPECT_EQ("fire.wav", spell->soundEffectFilename);
    EXPECT_EQ("fire-burst", spell->visualEffectId);
    EXPECT_EQ(SpellUsageContext::BattleOnly, spell->usageContext);
    EXPECT_EQ(nullptr, controller.getSpell("missing"));
}

TEST(ManageSpellController, AddSpellAddsValidSpellAndRejectsInvalidOrDuplicateSpell) {
    auto store = std::make_shared<SpellStore>();
    ManageSpellController controller("resources", store, std::nullopt);

    ASSERT_TRUE(controller.addSpell(makeSpellDTO()));
    EXPECT_NE(nullptr, store->findSpell("spl001"));
    EXPECT_FALSE(controller.addSpell(makeSpellDTO("spl001", "Another Spell")));
    EXPECT_FALSE(controller.getLastError().empty());

    auto invalidSpell = makeSpellDTO("spl002", "Invalid Spell");
    invalidSpell->mpCost = -1;
    EXPECT_FALSE(controller.addSpell(std::move(invalidSpell)));
    EXPECT_NE(nullptr, store->findSpell("spl001"));
    EXPECT_EQ(nullptr, store->findSpell("spl002"));
}

TEST(ManageSpellController, UpdateSpellRejectsNullInvalidMissingAndConflictingUpdates) {
    auto store = makeStoreWithSpell();
    ASSERT_TRUE(store->addSpell(std::make_shared<Spell>(SpellCreationInfo{
        "spl002", "Ice Bolt", "SpellTex", 2, "Spell description", 3,
        SpellEffectType::DirectDamage, 5, 12, 0, "", "", SpellUsageContext::BattleOnly})));
    ManageSpellController controller("resources", store, "spl001");

    EXPECT_FALSE(controller.updateSpell(nullptr, "spl001"));
    EXPECT_FALSE(controller.getLastError().empty());

    auto invalidSpell = makeSpellDTO("spl003", "Invalid");
    invalidSpell->usageContext = SpellUsageContext::BattleAndExploration;
    EXPECT_FALSE(controller.updateSpell(std::move(invalidSpell), "spl001"));
    EXPECT_NE(nullptr, store->findSpell("spl001"));

    EXPECT_FALSE(controller.updateSpell(makeSpellDTO("spl003", "Missing source"), "missing"));
    EXPECT_FALSE(controller.updateSpell(makeSpellDTO("spl002", "Conflict"), "spl001"));
    EXPECT_NE(nullptr, store->findSpell("spl001"));

    auto replacement = makeSpellDTO("spl004", "Updated Bolt");
    EXPECT_TRUE(controller.updateSpell(std::move(replacement), "spl001"));
    EXPECT_EQ(nullptr, store->findSpell("spl001"));
    EXPECT_EQ("Updated Bolt", controller.getSpell("spl004")->name);
}

TEST(ManageSpellController, DeleteSpellRemovesExistingSpellAndReportsMissingId) {
    auto store = makeStoreWithSpell();
    ManageSpellController controller("resources", store, std::nullopt);

    EXPECT_FALSE(controller.deleteSpell("missing"));
    EXPECT_FALSE(controller.getLastError().empty());
    EXPECT_TRUE(controller.deleteSpell("SPL001"));
    EXPECT_EQ(nullptr, store->findSpell("spl001"));
}
