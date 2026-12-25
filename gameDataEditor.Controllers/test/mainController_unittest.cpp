#include "armorItem.hpp"
#include "gameDataStorage.hpp"
#include "gameMap.hpp"
#include "itemStoreStorage.hpp"
#include "mainController.hpp"
#include "merchantInventory.hpp"
#include "npc.hpp"
#include "openChestActionPropertiesConverter.hpp"
#include "statsItem.hpp"
#include "texturePickerController.hpp"
#include "weaponItem.hpp"
#include <QGuiApplication>
#include <QImage>
#include <QTemporaryDir>
#include <boost/archive/binary_oarchive.hpp>
#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <memory>

using namespace gamedataeditor::controllers;
using namespace thewarrior::models;

class MainControllerLoadedGameData : public ::testing::Test {
  protected:
    void SetUp() override {
        ASSERT_TRUE(resources.isValid());
        const auto gameDataPath =
            std::filesystem::path(resources.path().toStdString()) / "gamedata" /
            "gameData.gdt";
        ASSERT_TRUE(
            std::filesystem::create_directories(gameDataPath.parent_path()));
        mapsPath = std::filesystem::path(resources.path().toStdString()) / "maps";
        ASSERT_TRUE(std::filesystem::create_directories(mapsPath));
        thewarrior::storage::GameDataStorage storage;
        ASSERT_NO_THROW(storage.saveGameData(gameDataPath.string(),
                                             std::make_shared<GameData>()));

        controller.setResourcesPath(resources.path().toStdString());
        ASSERT_TRUE(controller.loadOrCreateGameData())
            << controller.getLastError();
    }
    QTemporaryDir resources;
    std::filesystem::path mapsPath;
    MainController controller;
};

class MainControllerSampleWithOneItem : public MainControllerLoadedGameData {
  public:
    void SetUp() override {
        ASSERT_NO_FATAL_FAILURE(MainControllerLoadedGameData::SetUp());
        auto itemStore = controller.getItemStoreForEdition();
        itemStore->addItem(std::make_shared<Item>(ItemCreationInfo{
            .id = "ite001",
            .name = "Item1",
            .textureName = "Tex1",
            .textureIndex = 0,
        }));
    }
};

class MainControllerSampleWithOneItemPerCategory
    : public MainControllerLoadedGameData {
  public:
    void SetUp() override {
        ASSERT_NO_FATAL_FAILURE(MainControllerLoadedGameData::SetUp());
        auto itemStore = controller.getItemStoreForEdition();
        itemStore->addItem(std::make_shared<Item>(
            ItemCreationInfo{"ite001", "Item1", "Tex1", 0}));
        itemStore->addItem(std::make_shared<WeaponItem>(WeaponItemCreationInfo{
            "swd001",
            "Sword1",
            "Tex2",
            1,
            "A sword",
            2,
            1,
            2.1F,
            WeaponBodyPart::SecondaryHand,
        }));
        itemStore->addItem(std::make_shared<ArmorItem>(ArmorItemCreationInfo{
            "arm001",
            "Armor1",
            "Tex3",
            2,
            "",
            2,
            1,
            3.2F,
            ArmorBodyPart::Hands,
        }));
        itemStore->addItem(std::make_shared<StatsItem>(StatsItemCreationInfo{
            "pot001",
            "Potion1",
            "Tex4",
            3,
            "",
            2,
            1,
            Stats::Endurance,
            4.1F,
            true,
            0,
        }));
    }
};

TEST_F(MainControllerLoadedGameData,
       getItemCategories_WithEmptyItemStore_ReturnEmpty) {
    ASSERT_EQ(0, controller.getItemCategories().size());
}

TEST(MainControllerDirtyState, UnloadedControllerIsCleanAndCannotSave) {
    MainController controller;
    EXPECT_FALSE(controller.isDirty());
    EXPECT_FALSE(controller.saveGameData());
    EXPECT_EQ("No game data is loaded.", controller.getLastError());
}

TEST_F(MainControllerLoadedGameData, ReadingGameDataDoesNotMarkItDirty) {
    EXPECT_FALSE(controller.isDirty());
    controller.getItemStoreForEdition();
    controller.getItemCategories();
    controller.getItemStoreTexture();
    EXPECT_FALSE(controller.isDirty());
    EXPECT_FALSE(controller.deleteItem("absent"));
    EXPECT_FALSE(controller.isDirty());
}

TEST_F(MainControllerSampleWithOneItem,
       SavingSharedStoreChangesClearsDirtyStateAndPersistsData) {
    EXPECT_TRUE(controller.isDirty());
    ASSERT_TRUE(controller.saveGameData()) << controller.getLastError();
    EXPECT_FALSE(controller.isDirty());

    // Item editors mutate this same shared store rather than calling
    // MainController.
    const auto item = controller.getItemStoreForEdition()->getItems().front();
    item->setName("Edited item");
    EXPECT_TRUE(controller.isDirty());
    item->setName("Item1");
    EXPECT_FALSE(controller.isDirty());
    item->setName("Edited item");
    ASSERT_TRUE(controller.saveGameData()) << controller.getLastError();
    EXPECT_FALSE(controller.isDirty());

    MainController reloaded;
    reloaded.setResourcesPath(resources.path().toStdString());
    ASSERT_TRUE(reloaded.loadOrCreateGameData()) << reloaded.getLastError();
    EXPECT_FALSE(reloaded.isDirty());
    ASSERT_NE(nullptr, reloaded.getItemStore().findItem("ite001"));
    EXPECT_EQ("Edited item",
              reloaded.getItemStore().findItem("ite001")->getName());
    ASSERT_TRUE(controller.deleteItem("ite001"));
    EXPECT_TRUE(controller.isDirty());
    ASSERT_TRUE(controller.saveGameData());
    EXPECT_FALSE(controller.isDirty());
}

TEST_F(MainControllerSampleWithOneItemPerCategory,
       SavingPreservesAllItemTypesAndClearsDirtyState) {
    EXPECT_TRUE(controller.isDirty());
    ASSERT_TRUE(controller.saveGameData()) << controller.getLastError();
    EXPECT_FALSE(controller.isDirty());
    MainController reloaded;
    reloaded.setResourcesPath(resources.path().toStdString());
    ASSERT_TRUE(reloaded.loadOrCreateGameData()) << reloaded.getLastError();
    EXPECT_FALSE(reloaded.isDirty());
    ASSERT_EQ(4, reloaded.getItemStore().getItemCount());
    for (const auto &item : controller.getItemStore().getItems()) {
        const auto savedItem = reloaded.getItemStore().findItem(item->getId());
        ASSERT_NE(nullptr, savedItem);
        EXPECT_EQ(*item, *savedItem);
    }
}

TEST_F(MainControllerSampleWithOneItem,
       FailedSaveKeepsDirtyStateAndAllowsRetry) {
    const auto path = std::filesystem::path(resources.path().toStdString()) /
                      "gamedata" / "gameData.gdt";
    ASSERT_TRUE(std::filesystem::remove(path));
    ASSERT_TRUE(std::filesystem::create_directory(path));
    EXPECT_FALSE(controller.saveGameData());
    EXPECT_FALSE(controller.getLastError().empty());
    EXPECT_TRUE(controller.isDirty());
    EXPECT_NE(nullptr, controller.getItemStore().findItem("ite001"));
    ASSERT_TRUE(std::filesystem::remove(path));
    ASSERT_TRUE(controller.saveGameData()) << controller.getLastError();
    EXPECT_FALSE(controller.isDirty());
}

TEST_F(MainControllerSampleWithOneItem, getItemCategories_ReturnOneCategory) {
    auto itemCategories = controller.getItemCategories();
    ASSERT_EQ(1, itemCategories.size());
    ASSERT_TRUE(itemCategories.contains("Item"));
}

TEST_F(MainControllerSampleWithOneItemPerCategory,
       getItemCategories_ReturnFourCategories) {
    auto itemCategories = controller.getItemCategories();
    ASSERT_EQ(4, itemCategories.size());
    ASSERT_TRUE(itemCategories.contains("Item"));
    ASSERT_TRUE(itemCategories.contains("Weapon"));
    ASSERT_TRUE(itemCategories.contains("Armor"));
    ASSERT_TRUE(itemCategories.contains("Stats Item"));
}

TEST_F(MainControllerSampleWithOneItem,
       getItemsFromCategory_WithEmptyCategory_ReturnEmpty) {
    auto items = controller.getItemsFromCategory("");
    ASSERT_EQ(0, items.size());
}

TEST_F(MainControllerSampleWithOneItem,
       getItemsFromCategory_WithItem_Return1Item) {
    auto items = controller.getItemsFromCategory("Item");
    ASSERT_EQ(1, items.size());
    ASSERT_EQ("ite001", items[0].id);
    ASSERT_EQ("Item1", items[0].name);
}

TEST_F(MainControllerSampleWithOneItemPerCategory,
       getItemsFromCategory_WithStatsItem_Return1Item) {
    auto items = controller.getItemsFromCategory("Stats Item");
    ASSERT_EQ(1, items.size());
    ASSERT_EQ("pot001", items[0].id);
    ASSERT_EQ("Potion1", items[0].name);
}

TEST_F(MainControllerSampleWithOneItemPerCategory,
       getItemTypeFromItemId_WithNotExistantId_ReturnNullOpt) {
    ASSERT_FALSE(controller.getItemTypeFromItemId("ite000").has_value());
}

TEST_F(MainControllerSampleWithOneItemPerCategory,
       getItemTypeFromItemId_WithIte001_ReturnItem) {
    auto actual = controller.getItemTypeFromItemId("ite001");
    ASSERT_TRUE(actual.has_value());
    ASSERT_EQ(ItemType::Item, actual.value());
}

TEST_F(MainControllerSampleWithOneItemPerCategory,
       getItemTypeFromItemId_WithSwd001_ReturnWeapon) {
    auto actual = controller.getItemTypeFromItemId("swd001");
    ASSERT_TRUE(actual.has_value());
    ASSERT_EQ(ItemType::Weapon, actual.value());
}

TEST_F(MainControllerSampleWithOneItemPerCategory,
       getItemTypeFromItemId_WithArm001_ReturnArmor) {
    auto actual = controller.getItemTypeFromItemId("arm001");
    ASSERT_TRUE(actual.has_value());
    ASSERT_EQ(ItemType::Armor, actual.value());
}

TEST_F(MainControllerSampleWithOneItemPerCategory,
       getItemTypeFromItemId_WithPot001_ReturnPotion) {
    auto actual = controller.getItemTypeFromItemId("pot001");
    ASSERT_TRUE(actual.has_value());
    ASSERT_EQ(ItemType::StatsItem, actual.value());
}

class MainControllerPersistence : public ::testing::Test {
  protected:
    void SetUp() override {
        ASSERT_TRUE(resources.isValid());
        resourcesPath = resources.path().toStdString();
        gameDataPath =
            std::filesystem::path(resourcesPath) / "gamedata" / "gameData.gdt";
        controller.setResourcesPath(resourcesPath);
    }
    QTemporaryDir resources;
    std::string resourcesPath;
    std::filesystem::path gameDataPath;
    MainController controller;
};

TEST_F(MainControllerPersistence,
       MissingArchivesReturnsFalseWithoutCreatingGameData) {
    EXPECT_FALSE(controller.loadOrCreateGameData());
    EXPECT_NE(std::string::npos,
              controller.getLastError().find("items/itemstore.itm"));
    EXPECT_FALSE(std::filesystem::exists(gameDataPath));
}

TEST_F(MainControllerPersistence, LoadsExistingGameDataInsteadOfLegacyStore) {
    std::filesystem::create_directories(gameDataPath.parent_path());
    auto data = std::make_shared<GameData>();
    ASSERT_TRUE(data->getItemStoreForEdition()->addItem(std::make_shared<Item>(
        ItemCreationInfo{"ite001", "Saved item", "Tex1", 0})));
    thewarrior::storage::GameDataStorage storage;
    storage.saveGameData(gameDataPath.string(), data);
    std::filesystem::create_directories(std::filesystem::path(resourcesPath) /
                                        "items");
    auto legacy = std::make_shared<ItemStore>();
    ASSERT_TRUE(legacy->addItem(std::make_shared<Item>(
        ItemCreationInfo{"old001", "Legacy item", "Tex1", 0})));
    thewarrior::storage::ItemStoreStorage legacyStorage;
    legacyStorage.saveItemStore(resourcesPath + "/items/itemstore.itm", legacy);

    ASSERT_TRUE(controller.loadOrCreateGameData()) << controller.getLastError();
    ASSERT_EQ(1, controller.getItemStore().getItemCount());
    ASSERT_NE(nullptr, controller.getItemStore().findItem("ite001"));
    EXPECT_EQ("Saved item",
              controller.getItemStore().findItem("ite001")->getName());
    EXPECT_EQ(nullptr, controller.getItemStore().findItem("old001"));
}

TEST_F(MainControllerPersistence, MigratesLegacyItemStoreAndPersistsIt) {
    std::filesystem::create_directories(std::filesystem::path(resourcesPath) /
                                        "items");
    auto legacy = std::make_shared<ItemStore>();
    ASSERT_TRUE(legacy->addItem(std::make_shared<WeaponItem>(
        WeaponItemCreationInfo{"swd001", "Sword1", "Tex1", 0, "", 10, 5, 2.5F,
                               WeaponBodyPart::MainHand})));
    ASSERT_TRUE(legacy->getTextureContainerForEdition().addTexture(
        TextureInfo{"Tex1", "items.png", 32, 32, 16, 16}));
    thewarrior::storage::ItemStoreStorage legacyStorage;
    legacyStorage.saveItemStore(resourcesPath + "/items/itemstore.itm", legacy);

    ASSERT_TRUE(controller.loadOrCreateGameData()) << controller.getLastError();
    EXPECT_EQ(1, controller.getItemStore().getItemCount());
    EXPECT_EQ(1, controller.getItemStore().getTextureContainer().getCount());
    auto saved = std::make_shared<GameData>();
    thewarrior::storage::GameDataStorage storage;
    storage.loadGameData(gameDataPath.string(), saved);
    auto item = saved->getItemStore().findItem("swd001");
    ASSERT_NE(nullptr, item);
    EXPECT_EQ(ItemType::Weapon, item->getType());
    EXPECT_TRUE(*legacy->findItem("swd001") == *item);
    EXPECT_EQ(1, saved->getItemStore().getTextureContainer().getCount());
}

TEST_F(MainControllerPersistence, CorruptGameDataReturnsFalseAndReportsError) {
    std::filesystem::create_directories(gameDataPath.parent_path());
    {
        std::ofstream file(gameDataPath, std::ios::binary);
        file << "invalid game data";
    }
    EXPECT_FALSE(controller.loadOrCreateGameData());
    EXPECT_EQ("Unable to read the content of the gameData " +
                  gameDataPath.string(),
              controller.getLastError());
}

TEST_F(MainControllerPersistence,
       CorruptLegacyStoreReturnsFalseWithoutSavingGameData) {
    std::filesystem::create_directories(std::filesystem::path(resourcesPath) /
                                        "items");
    const auto legacyPath = resourcesPath + "/items/itemstore.itm";
    {
        std::ofstream file(legacyPath, std::ios::binary);
        file << "invalid item store";
    }
    EXPECT_FALSE(controller.loadOrCreateGameData());
    EXPECT_EQ("Unable to read the content of the itemStore " + legacyPath,
              controller.getLastError());
    EXPECT_FALSE(std::filesystem::exists(gameDataPath));
}

TEST_F(MainControllerPersistence,
       ResourcesPathThatIsAFileReturnsFalseAndReportsError) {
    const auto blockedPath = resourcesPath + "/blocked";
    {
        std::ofstream file(blockedPath);
    }
    controller.setResourcesPath(blockedPath);
    EXPECT_FALSE(controller.loadOrCreateGameData());
    EXPECT_FALSE(controller.getLastError().empty());
}

TEST_F(MainControllerLoadedGameData, EditingAccessorUpdatesReadableStore) {
    auto store = controller.getItemStoreForEdition();
    ASSERT_NE(nullptr, store);
    EXPECT_EQ(store.get(), &controller.getItemStore());
    ASSERT_TRUE(store->addItem(std::make_shared<Item>(
        ItemCreationInfo{"ite001", "Item1", "Tex1", 0})));
    EXPECT_NE(nullptr, controller.getItemStore().findItem("ite001"));
}

TEST_F(MainControllerSampleWithOneItem, DeleteExistingItemUpdatesSharedStore) {
    auto store = controller.getItemStoreForEdition();
    ASSERT_TRUE(controller.deleteItem("ite001"));
    EXPECT_EQ(nullptr, store->findItem("ite001"));
    EXPECT_EQ(0, controller.getItemStore().getItemCount());
    EXPECT_TRUE(controller.getItemCategories().empty());
}

TEST_F(MainControllerSampleWithOneItem,
       DeleteMissingItemReportsErrorAndKeepsExistingItem) {
    EXPECT_FALSE(controller.deleteItem("missing"));
    EXPECT_EQ("Unable to delete the item missing", controller.getLastError());
    EXPECT_NE(nullptr, controller.getItemStore().findItem("ite001"));
}

namespace {

void writeMap(const std::filesystem::path &path, const GameMap &map) {
    std::ofstream file(path, std::ios::binary);
    ASSERT_TRUE(file.is_open());
    ASSERT_NO_THROW({
        boost::archive::binary_oarchive archive(file);
        archive << map;
    });
    file.close();
    ASSERT_TRUE(file.good());
}

} // namespace

TEST_F(MainControllerSampleWithOneItem, DeleteItemReferencedByMapIsRejected) {
    GameMap map(2, 2);
    MerchantInventory inventory("Town shop",
                                MerchantInventoryType::WeaponsAndArmors);
    ASSERT_TRUE(inventory.addItem("ite001"));
    ASSERT_TRUE(map.addMerchantInventory(inventory));
    ASSERT_NO_FATAL_FAILURE(writeMap(mapsPath / "town.map", map));

    EXPECT_FALSE(controller.deleteItem("ite001"));
    EXPECT_NE(nullptr, controller.getItemStore().findItem("ite001"));
    EXPECT_FALSE(controller.getLastError().empty());
    const auto &references =
        controller.getItemMapReferencesAfterDeletionAttempt();
    ASSERT_EQ(1U, references.size());
    EXPECT_EQ("town", references.front().mapName);
    EXPECT_EQ("Merchant inventory 'Town shop'", references.front().source);
}

TEST_F(MainControllerSampleWithOneItem, DeleteItemInChestIsRejected) {
    GameMap map(2, 2);
    OpenChestActionProperties chest;
    chest.setContentType(ChestContentType::Item);
    chest.setItemId("ite001");
    map.getTileForEditing(Point<>(1, 0))
        .addTrigger(MapTileTrigger(
            MapTileTriggerEvent::ActionButtonPressed,
            MapTileTriggerCondition::None, MapTileTriggerAction::OpenChest,
            OpenChestActionPropertiesConverter::toMap(chest)));
    ASSERT_NO_FATAL_FAILURE(writeMap(mapsPath / "chest.map", map));
    EXPECT_FALSE(controller.deleteItem("ite001"));
    EXPECT_NE(nullptr, controller.getItemStore().findItem("ite001"));
    const auto &references =
        controller.getItemMapReferencesAfterDeletionAttempt();
    ASSERT_EQ(1U, references.size());
    EXPECT_EQ("chest", references.front().mapName);
    EXPECT_EQ("Treasure chest at cell (1, 0)", references.front().source);
}

TEST_F(MainControllerSampleWithOneItem,
       DeleteItemRewardFromNpcConversationIsRejected) {
    ConversationScenario scenario(
        "scenario", "",
        {ConversationNode("reward", ConversationAction(RewardAction{
                                        ItemReward{
                                            .itemId = "ite001", .quantity = 1,
                                        },
                                    }))});
    GameMap map(1, 1);
    ASSERT_TRUE(map.addNPC(NPC(NPCCreationInfo{.id = "npc001",
                                               .name = "Guide",
                                               .conversationScenarios = {scenario}})));
    ASSERT_NO_FATAL_FAILURE(writeMap(mapsPath / "npc.map", map));
    EXPECT_FALSE(controller.deleteItem("ite001"));
    EXPECT_NE(nullptr, controller.getItemStore().findItem("ite001"));
    const auto &references =
        controller.getItemMapReferencesAfterDeletionAttempt();
    ASSERT_EQ(1U, references.size());
    EXPECT_EQ("npc", references.front().mapName);
    EXPECT_EQ("NPC 'npc001' conversation 'scenario', reward node 'reward'",
              references.front().source);
}

TEST_F(MainControllerSampleWithOneItem,
       DeleteItemRewardFromTileConversationIsRejected) {
    const ConversationScenario scenario(
        "scenario", "",
        {ConversationNode("reward", ConversationAction(RewardAction{
                                        ItemReward{
                                            .itemId = "ite001",
                                            .quantity = 1,
                                        }}))});
    GameMap map(2, 2);
    MapTileTrigger trigger;
    trigger.setEvent(MapTileTriggerEvent::ActionButtonPressed);
    trigger.setConversationScenario(scenario);
    map.getTileForEditing(Point<>(0, 1)).addTrigger(trigger);
    ASSERT_NO_FATAL_FAILURE(writeMap(mapsPath / "tile.map", map));

    EXPECT_FALSE(controller.deleteItem("ite001"));
    EXPECT_NE(nullptr, controller.getItemStore().findItem("ite001"));
    const auto &references =
        controller.getItemMapReferencesAfterDeletionAttempt();
    ASSERT_EQ(1U, references.size());
    EXPECT_EQ("tile", references.front().mapName);
    EXPECT_EQ(
        "Tile at cell (0, 1) conversation 'scenario', reward node 'reward'",
        references.front().source);
}

TEST_F(MainControllerSampleWithOneItem, DeleteItemWithPriceOverrideIsRejected) {
    GameMap map(1, 1);
    MerchantInventory inventory("Town shop",
                                MerchantInventoryType::WeaponsAndArmors);
    ASSERT_TRUE(inventory.setPriceOverride("ite001", ItemPriceOverride{10, 5}));
    ASSERT_TRUE(map.addMerchantInventory(inventory));
    ASSERT_NO_FATAL_FAILURE(writeMap(mapsPath / "shop.map", map));
    EXPECT_FALSE(controller.deleteItem("ite001"));
    EXPECT_NE(nullptr, controller.getItemStore().findItem("ite001"));
    const auto &references =
        controller.getItemMapReferencesAfterDeletionAttempt();
    ASSERT_EQ(1U, references.size());
    EXPECT_EQ("shop", references.front().mapName);
    EXPECT_EQ("Price override in merchant inventory 'Town shop'",
              references.front().source);
}

TEST_F(MainControllerSampleWithOneItem, DeleteItemFailsWhenMapsFolderIsMissing) {
    ASSERT_TRUE(std::filesystem::remove(mapsPath));

    EXPECT_FALSE(controller.deleteItem("ite001"));
    EXPECT_EQ("Unable to find the maps folder", controller.getLastError());
    EXPECT_NE(nullptr, controller.getItemStore().findItem("ite001"));
    EXPECT_TRUE(controller.getItemMapReferencesAfterDeletionAttempt().empty());
}

TEST_F(MainControllerSampleWithOneItem, DeleteItemFailsWhenMapCannotBeRead) {
    std::ofstream(mapsPath / "broken.map", std::ios::binary) << "invalid map";
    EXPECT_FALSE(controller.deleteItem("ite001"));
    EXPECT_NE(nullptr, controller.getItemStore().findItem("ite001"));
    EXPECT_FALSE(controller.getLastError().empty());
}

TEST_F(MainControllerLoadedGameData, CategoryNameMapsToItemType) {
    EXPECT_EQ(ItemType::Item, controller.getItemTypeFromCategoryName("Item"));
    EXPECT_EQ(ItemType::Weapon,
              controller.getItemTypeFromCategoryName("Weapon"));
    EXPECT_EQ(ItemType::Armor, controller.getItemTypeFromCategoryName("Armor"));
    EXPECT_EQ(ItemType::StatsItem,
              controller.getItemTypeFromCategoryName("Stats Item"));
    EXPECT_FALSE(controller.getItemTypeFromCategoryName("unknown").has_value());
}

TEST_F(MainControllerSampleWithOneItemPerCategory,
       UnknownCategoryReturnsEmptyList) {
    EXPECT_TRUE(controller.getItemsFromCategory("unknown").empty());
}

TEST_F(MainControllerSampleWithOneItemPerCategory,
       ListIncludesPricesDescriptionAndSpecificFields) {
    auto items = controller.getItemsFromCategory("Item");
    ASSERT_EQ(1, items.size());
    EXPECT_TRUE(
        std::holds_alternative<std::monostate>(items[0].specificFields));

    auto weapons = controller.getItemsFromCategory("Weapon");
    ASSERT_EQ(1, weapons.size());
    EXPECT_EQ("swd001", weapons[0].id);
    EXPECT_EQ("Sword1", weapons[0].name);
    EXPECT_EQ("A sword", weapons[0].description);
    EXPECT_EQ(2, weapons[0].defaultBuyPrice);
    EXPECT_EQ(1, weapons[0].defaultSellPrice);
    ASSERT_TRUE(
        std::holds_alternative<WeaponListFields>(weapons[0].specificFields));
    const auto &weapon = std::get<WeaponListFields>(weapons[0].specificFields);
    EXPECT_EQ("Secondary hand", weapon.bodyPart);
    EXPECT_FLOAT_EQ(2.1F, weapon.attackGain);

    auto armors = controller.getItemsFromCategory("Armor");
    ASSERT_EQ(1, armors.size());
    ASSERT_TRUE(
        std::holds_alternative<ArmorListFields>(armors[0].specificFields));
    const auto &armor = std::get<ArmorListFields>(armors[0].specificFields);
    EXPECT_EQ("Hands", armor.bodyPart);
    EXPECT_FLOAT_EQ(3.2F, armor.defenseGain);

    auto potions = controller.getItemsFromCategory("Stats Item");
    ASSERT_EQ(1, potions.size());
    ASSERT_TRUE(
        std::holds_alternative<StatsItemListFields>(potions[0].specificFields));
    const auto &potion =
        std::get<StatsItemListFields>(potions[0].specificFields);
    EXPECT_EQ("Endurance", potion.statChanging);
    EXPECT_FLOAT_EQ(4.1F, potion.gain);
    EXPECT_TRUE(potion.limitOfOneApplied);
    EXPECT_EQ(0, potion.durationInTurns);
}

TEST_F(MainControllerSampleWithOneItem,
       IconsSkipMissingItemsAndMissingTextures) {
    EXPECT_TRUE(controller
                    .getIconsFromItemIds({"missing", "ite001"},
                                         resources.path().toStdString())
                    .empty());
}

class MainControllerWithTexture : public MainControllerLoadedGameData {
  protected:
    void SetUp() override {
        ASSERT_NO_FATAL_FAILURE(MainControllerLoadedGameData::SetUp());
        ASSERT_TRUE(controller.getItemStoreForEdition()
                        ->getTextureContainerForEdition()
                        .addTexture(TextureInfo{"ItemsTile", "items.png", 512,
                                                256, 32, 16}));
    }

    void expectOriginalTexture() {
        const auto &container = controller.getItemStore().getTextureContainer();
        ASSERT_EQ(1, container.getCount());
        const auto texture = container.getTextureByName("ItemsTile");
        ASSERT_TRUE(texture.has_value());
        EXPECT_EQ("items.png", texture->get().getFilename());
        EXPECT_EQ(512, texture->get().getWidth());
        EXPECT_EQ(256, texture->get().getHeight());
        EXPECT_EQ(32, texture->get().getTileWidth());
        EXPECT_EQ(16, texture->get().getTileHeight());
    }
};

TEST_F(MainControllerLoadedGameData,
       getItemStoreTexture_WithNoTexture_ReturnsNull) {
    EXPECT_EQ(nullptr, controller.getItemStoreTexture());
}

TEST_F(MainControllerWithTexture,
       getItemStoreTexture_ReturnsAllFieldsAsIndependentCopy) {
    auto texture = controller.getItemStoreTexture();
    ASSERT_NE(nullptr, texture);
    EXPECT_EQ("ItemsTile", texture->name);
    EXPECT_EQ("items.png", texture->filename);
    EXPECT_EQ(512, texture->width);
    EXPECT_EQ(256, texture->height);
    EXPECT_EQ(32, texture->tileWidth);
    EXPECT_EQ(16, texture->tileHeight);

    texture->name = "Changed";
    texture->filename = "changed.png";
    texture->width = 128;
    expectOriginalTexture();
}

TEST_F(MainControllerLoadedGameData,
       StatsListIncludesVitalityStrengthAndDuration) {
    auto store = controller.getItemStoreForEdition();
    ASSERT_TRUE(
        store->addItem(std::make_shared<StatsItem>(StatsItemCreationInfo{
            "vit001", "Vitality potion", "ItemsTile", 0, "Restores vitality",
            12, 6, Stats::Vitality, 7.5F, false, 3})));
    ASSERT_TRUE(
        store->addItem(std::make_shared<StatsItem>(StatsItemCreationInfo{
            "str001", "Strength potion", "ItemsTile", 1, "Adds strength", 20,
            10, Stats::Strength, 2.5F, true, 5})));

    const auto items = controller.getItemsFromCategory("Stats Item");
    ASSERT_EQ(2, items.size());
    for (const auto &item : items) {
        SCOPED_TRACE(item.id);
        ASSERT_TRUE(
            std::holds_alternative<StatsItemListFields>(item.specificFields));
        const auto &fields = std::get<StatsItemListFields>(item.specificFields);
        if (item.id == "vit001") {
            EXPECT_EQ("Vitality", fields.statChanging);
            EXPECT_FLOAT_EQ(7.5F, fields.gain);
            EXPECT_FALSE(fields.limitOfOneApplied);
            EXPECT_EQ(3, fields.durationInTurns);
            EXPECT_EQ("Restores vitality", item.description);
            EXPECT_EQ(12, item.defaultBuyPrice);
            EXPECT_EQ(6, item.defaultSellPrice);
        } else {
            ASSERT_EQ("str001", item.id);
            EXPECT_EQ("Strength", fields.statChanging);
            EXPECT_FLOAT_EQ(2.5F, fields.gain);
            EXPECT_TRUE(fields.limitOfOneApplied);
            EXPECT_EQ(5, fields.durationInTurns);
        }
    }
}

TEST_F(MainControllerLoadedGameData,
       IconsExtractDistinctTilesFromSharedTexture) {
    int argc = 3;
    char program[] = "mainController_icons_test";
    char platformOption[] = "-platform";
    char platform[] = "offscreen";
    char *argv[] = {program, platformOption, platform, nullptr};
    QGuiApplication app(argc, argv);
    const auto texturesPath =
        std::filesystem::path(resources.path().toStdString()) / "textures";
    std::filesystem::create_directories(texturesPath);
    QImage image(32, 16, QImage::Format_ARGB32);
    image.fill(Qt::red);
    for (int y = 0; y < 16; ++y) {
        for (int x = 16; x < 32; ++x) {
            image.setPixelColor(x, y, Qt::blue);
        }
    }
    ASSERT_TRUE(image.save(
        QString::fromStdString((texturesPath / "items.png").string())));
    auto store = controller.getItemStoreForEdition();
    ASSERT_TRUE(store->getTextureContainerForEdition().addTexture(
        TextureInfo{"ItemsTile", "items.png", 32, 16, 16, 16}));
    ASSERT_TRUE(store->addItem(std::make_shared<Item>(
        ItemCreationInfo{"red001", "Red item", "ItemsTile", 0})));
    ASSERT_TRUE(store->addItem(std::make_shared<Item>(
        ItemCreationInfo{"blu001", "Blue item", "ItemsTile", 1})));

    const auto icons = controller.getIconsFromItemIds(
        {"red001", "blu001", "missing"}, resources.path().toStdString());
    ASSERT_EQ(2, icons.size());
    ASSERT_EQ(1, icons.count("red001"));
    ASSERT_EQ(1, icons.count("blu001"));
    const auto red = icons.at("red001").pixmap(16, 16).toImage();
    const auto blue = icons.at("blu001").pixmap(16, 16).toImage();
    ASSERT_FALSE(red.isNull());
    ASSERT_FALSE(blue.isNull());
    EXPECT_EQ(QSize(16, 16), red.size());
    EXPECT_EQ(QSize(16, 16), blue.size());
    EXPECT_EQ(QColor(Qt::red), red.pixelColor(8, 8));
    EXPECT_EQ(QColor(Qt::blue), blue.pixelColor(8, 8));
}
