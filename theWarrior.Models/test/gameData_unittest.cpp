#include "gameData.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <sstream>
#include <boost/archive/binary_iarchive.hpp>
#include <boost/archive/binary_oarchive.hpp>

using namespace thewarrior::models;

TEST(GameData, DefaultConstructedStoreIsEmptyAndErrorIsEmpty) {
    GameData data;
    //ASSERT_NE(nullptr, data.getItemStoreForEdition());
    EXPECT_EQ(0, data.getItemStore().getItemCount());
    EXPECT_TRUE(data.getLastError().empty());
}

TEST(GameData, EditingAccessorSharesTheStoreWithReadAccessor) {
    GameData data;
    auto store = data.getItemStoreForEdition();
    EXPECT_EQ(store, data.getItemStoreForEdition());
    EXPECT_EQ(store.get(), &data.getItemStore());
    ASSERT_TRUE(store->addItem(std::make_shared<Item>(
        ItemCreationInfo{"ite001", "Item1", "Tex1", 0})));
    EXPECT_NE(nullptr, data.getItemStore().findItem("ite001"));
    ASSERT_TRUE(store->removeItem("ite001"));
    EXPECT_EQ(0, data.getItemStore().getItemCount());
}

TEST(GameData, SeparateInstancesHaveIndependentStores) {
    GameData first;
    GameData second;
    ASSERT_TRUE(first.getItemStoreForEdition()->addItem(std::make_shared<Item>(
        ItemCreationInfo{"ite001", "Item1", "Tex1", 0})));
    EXPECT_EQ(0, second.getItemStore().getItemCount());
}

TEST(GameData, SharedStoreRemainsUsableAfterGameDataIsDestroyed) {
    std::shared_ptr<ItemStore> store;
    {
        GameData data;
        store = data.getItemStoreForEdition();
    }
    ASSERT_TRUE(store->addItem(std::make_shared<Item>(
        ItemCreationInfo{"ite001", "Item1", "Tex1", 0})));
    EXPECT_EQ(1, store->getItemCount());
}

TEST(GameData, SetItemStoreReplacesContentsWithoutInvalidatingEditingAccess) {
    GameData data;
    auto editorStore = data.getItemStoreForEdition();
    ASSERT_TRUE(editorStore->addItem(std::make_shared<Item>(
        ItemCreationInfo{"old001", "Old item", "Tex1", 0})));
    ItemStore replacement;
    ASSERT_TRUE(replacement.addItem(std::make_shared<Item>(
        ItemCreationInfo{"new001", "New item", "Tex1", 0})));
    ASSERT_TRUE(replacement.getTextureContainerForEdition().addTexture(
        TextureInfo{"Tex1", "items.png", 32, 32, 16, 16}));

    data.setItemStore(replacement);

    EXPECT_EQ(editorStore, data.getItemStoreForEdition());
    EXPECT_EQ(nullptr, editorStore->findItem("old001"));
    EXPECT_NE(nullptr, editorStore->findItem("new001"));
    EXPECT_EQ(1, editorStore->getTextureContainer().getCount());
    ASSERT_TRUE(replacement.removeItem("new001"));
    EXPECT_NE(nullptr, editorStore->findItem("new001"));
}

TEST(GameData, SetEmptyItemStoreClearsContents) {
    GameData data;
    ASSERT_TRUE(data.getItemStoreForEdition()->addItem(std::make_shared<Item>(
        ItemCreationInfo{"ite001", "Item1", "Tex1", 0})));
    data.setItemStore(ItemStore{});
    EXPECT_EQ(0, data.getItemStore().getItemCount());
}

namespace {

std::shared_ptr<Spell> makeSpell(const std::string &id, const std::string &name) {
    return std::make_shared<Spell>(SpellCreationInfo{
        id, name, "SpellTex", 2, "Spell description", 1, SpellEffectType::DirectDamage,
        2, 5, 0, "", "", SpellUsageContext::BattleOnly});
}

}  // namespace

TEST(GameData, SpellStoreStartsEmptyAndSharesEditingAccess) {
    GameData data;
    EXPECT_EQ(0U, data.getSpellStore().getSpellCount());

    const auto store = data.getSpellStoreForEdition();
    ASSERT_NE(nullptr, store);
    EXPECT_EQ(store.get(), &data.getSpellStore());
    EXPECT_EQ(store, data.getSpellStoreForEdition());

    const auto spell = makeSpell("spl001", "Fire Bolt");
    ASSERT_TRUE(store->addSpell(spell));
    EXPECT_EQ(spell, data.getSpellStore().findSpell("spl001"));
    ASSERT_TRUE(store->removeSpell("spl001"));
    EXPECT_EQ(0U, data.getSpellStore().getSpellCount());
}

TEST(GameData, SeparateInstancesHaveIndependentSpellStores) {
    GameData first;
    GameData second;
    ASSERT_TRUE(first.getSpellStoreForEdition()->addSpell(makeSpell("spl001", "Fire Bolt")));
    EXPECT_EQ(0U, second.getSpellStore().getSpellCount());
}

TEST(GameData, SharedSpellStoreRemainsUsableAfterGameDataIsDestroyed) {
    std::shared_ptr<SpellStore> store;
    {
        GameData data;
        store = data.getSpellStoreForEdition();
    }
    ASSERT_NE(nullptr, store);
    ASSERT_TRUE(store->addSpell(makeSpell("spl001", "Fire Bolt")));
    EXPECT_EQ(1U, store->getSpellCount());
}

TEST(GameData, SetSpellStoreReplacesContentsWithoutInvalidatingEditingAccess) {
    GameData data;
    const auto editorStore = data.getSpellStoreForEdition();
    ASSERT_TRUE(editorStore->addSpell(makeSpell("old001", "Fire Bolt")));

    SpellStore replacement;
    ASSERT_TRUE(replacement.addSpell(makeSpell("new001", "Ice Bolt")));
    ASSERT_TRUE(replacement.getTextureContainerForEdition().addTexture(
        TextureInfo{"SpellTex", "spells.png", 32, 32, 16, 16}));

    data.setSpellStore(replacement);

    EXPECT_EQ(editorStore, data.getSpellStoreForEdition());
    EXPECT_EQ(nullptr, data.getSpellStore().findSpell("old001"));
    const auto spell = data.getSpellStore().findSpell("new001");
    ASSERT_NE(nullptr, spell);
    EXPECT_EQ("SpellTex", spell->getTextureName());
    EXPECT_EQ(2, spell->getTextureIndex());
    EXPECT_TRUE(data.getSpellStore().getTextureContainer().getTextureByName(spell->getTextureName()));
    EXPECT_EQ(1U, data.getSpellStore().getTextureContainer().getCount());
    ASSERT_TRUE(replacement.removeSpell("new001"));
    EXPECT_NE(nullptr, data.getSpellStore().findSpell("new001"));
}

TEST(GameData, SetEmptySpellStoreClearsContents) {
    GameData data;
    ASSERT_TRUE(data.getSpellStoreForEdition()->addSpell(makeSpell("spl001", "Fire Bolt")));
    data.setSpellStore(SpellStore{});
    EXPECT_EQ(0U, data.getSpellStore().getSpellCount());
}

TEST(GameData, SpellEffectsSurviveArchiveRoundTrip) {
    GameData original;
    auto spell = makeSpell("spl001", "Fire Bolt");
    spell->setSoundEffectFilename("fire.wav");
    spell->setVisualdEffectId("fire-burst");
    ASSERT_TRUE(original.getSpellStoreForEdition()->addSpell(spell));

    std::stringstream stream;
    {
        boost::archive::binary_oarchive archive(stream);
        archive << original;
    }

    GameData restored;
    boost::archive::binary_iarchive archive(stream);
    archive >> restored;

    const auto restoredSpell = restored.getSpellStore().findSpell("spl001");
    ASSERT_NE(nullptr, restoredSpell);
    EXPECT_EQ("fire.wav", restoredSpell->getSoundEffectFilename());
    EXPECT_EQ("fire-burst", restoredSpell->getVisualEffectId());
}
