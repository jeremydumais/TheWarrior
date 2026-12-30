#include "spellStore.hpp"
#include <gtest/gtest.h>

using namespace thewarrior::models;

namespace {

std::shared_ptr<Spell> makeSpell(const std::string &id, const std::string &name) {
    return std::make_shared<Spell>(SpellCreationInfo{
        id, name, "SpellTex", 2, "Spell description", 1, SpellEffectType::DirectDamage,
        2, 5, 0, "", "", SpellUsageContext::BattleOnly});
}

TEST(SpellStore, AddRejectsDuplicateIdOrNormalizedName) {
    SpellStore store;
    ASSERT_TRUE(store.addSpell(makeSpell("SPL001", "Fire Bolt")));

    EXPECT_FALSE(store.addSpell(makeSpell("spl001", "Ice Bolt")));
    EXPECT_EQ("A spell with ID 'spl001' already exists.", store.getLastError());
    EXPECT_FALSE(store.addSpell(makeSpell("SPL002", "  fIrE bOlT\t")));
    EXPECT_EQ("A spell named '  fIrE bOlT\t' already exists.", store.getLastError());
    EXPECT_EQ(1U, store.getSpellCount());
    EXPECT_TRUE(store.addSpell(makeSpell("SPL002", "Ice Bolt")));
    EXPECT_TRUE(store.getLastError().empty());
}

TEST(SpellStore, ReplacePreservesOriginalOnConflict) {
    SpellStore store;
    const auto original = makeSpell("SPL001", "Fire Bolt");
    ASSERT_TRUE(store.addSpell(original));
    ASSERT_TRUE(store.addSpell(makeSpell("SPL002", "Ice Bolt")));

    EXPECT_FALSE(store.replaceSpell("spl001", makeSpell("spl002", "Fire Bolt")));
    EXPECT_EQ("A spell with ID 'spl002' already exists.", store.getLastError());
    EXPECT_EQ(original, store.findSpell("SPL001"));
    EXPECT_FALSE(store.replaceSpell("SPL001", makeSpell("SPL003", " ice bolt ")));
    EXPECT_EQ("A spell named ' ice bolt ' already exists.", store.getLastError());
    EXPECT_EQ(original, store.findSpell("SPL001"));
    EXPECT_EQ(2U, store.getSpellCount());
    EXPECT_TRUE(store.replaceSpell("SPL001", original));
    EXPECT_TRUE(store.getLastError().empty());
}

TEST(SpellStore, ReplaceCanKeepItsOwnNormalizedName) {
    SpellStore store;
    ASSERT_TRUE(store.addSpell(makeSpell("SPL001", "Fire Bolt")));

    const auto sameId = makeSpell("spl001", " fire bolt ");
    ASSERT_TRUE(store.replaceSpell("SPL001", sameId));
    EXPECT_EQ(sameId, store.findSpell("SPL001"));

    const auto newId = makeSpell("SPL002", "FIRE BOLT");
    ASSERT_TRUE(store.replaceSpell("SPL001", newId));
    EXPECT_FALSE(store.isSpellExists("SPL001"));
    EXPECT_EQ(newId, store.findSpell("SPL002"));
    EXPECT_EQ(1U, store.getSpellCount());
}

TEST(SpellStore, RejectsNullSpells) {
    SpellStore store;
    const auto original = makeSpell("SPL001", "Fire Bolt");
    ASSERT_TRUE(store.addSpell(original));

    EXPECT_FALSE(store.addSpell(nullptr));
    EXPECT_EQ("Cannot add a null spell.", store.getLastError());
    EXPECT_FALSE(store.replaceSpell("SPL001", nullptr));
    EXPECT_EQ("Cannot replace a spell with a null spell.", store.getLastError());
    EXPECT_EQ(original, store.findSpell("SPL001"));
    EXPECT_EQ(1U, store.getSpellCount());
}

TEST(SpellStore, ReplaceRejectsMissingId) {
    SpellStore store;

    EXPECT_FALSE(store.replaceSpell("SPL001", makeSpell("SPL002", "Ice Bolt")));
    EXPECT_EQ("Cannot replace spell with ID 'SPL001' because it does not exist.",
              store.getLastError());
    EXPECT_EQ(0U, store.getSpellCount());
}

TEST(SpellStore, RemoveReportsMissingIdAndClearsErrorOnSuccess) {
    SpellStore store;
    ASSERT_TRUE(store.addSpell(makeSpell("SPL001", "Fire Bolt")));

    EXPECT_FALSE(store.removeSpell("SPL002"));
    EXPECT_EQ("Cannot remove spell with ID 'SPL002' because it does not exist.",
              store.getLastError());
    EXPECT_EQ(1U, store.getSpellCount());

    EXPECT_TRUE(store.removeSpell("spl001"));
    EXPECT_TRUE(store.getLastError().empty());
    EXPECT_FALSE(store.isSpellExists("SPL001"));
    EXPECT_EQ(0U, store.getSpellCount());
    EXPECT_TRUE(store.addSpell(makeSpell("SPL001", "Fire Bolt")));
}

TEST(SpellStore, LookupAndListingHandleEmptyAndPopulatedStores) {
    SpellStore store;
    EXPECT_TRUE(store.getLastError().empty());
    EXPECT_TRUE(store.getSpells().empty());
    EXPECT_EQ(nullptr, store.findSpell("SPL001"));

    const auto first = makeSpell("SPL001", "Fire Bolt");
    const auto second = makeSpell("SPL002", "Ice Bolt");
    ASSERT_TRUE(store.addSpell(second));
    ASSERT_TRUE(store.addSpell(first));

    EXPECT_TRUE(store.isSpellExists("spl001"));
    EXPECT_EQ(first, store.findSpell("spl001"));
    const std::vector<std::shared_ptr<Spell>> expected{first, second};
    EXPECT_EQ(expected, store.getSpells());
}

TEST(SpellStore, TextureAccessorsReferToSameContainer) {
    SpellStore store;
    const SpellStore &readOnlyStore = store;

    EXPECT_EQ(&store.getTextureContainerForEdition(), &readOnlyStore.getTextureContainer());
}

}  // namespace
