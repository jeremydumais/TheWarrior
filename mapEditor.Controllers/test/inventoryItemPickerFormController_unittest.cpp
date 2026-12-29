#include <gtest/gtest.h>
#include "inventoryItemPickerFormController.hpp"
#include "armorItem.hpp"

namespace mapeditor::controllers::test {

using thewarrior::models::ArmorBodyPart;
using thewarrior::models::ArmorItem;
using thewarrior::models::ArmorItemCreationInfo;
using thewarrior::models::GameData;
using thewarrior::models::Item;
using thewarrior::models::ItemCreationInfo;
using thewarrior::models::ItemType;

TEST(InventoryItemPickerFormControllerTest, FiltersCategoriesAndItemsByAllowedTypes) {
    auto gameData = std::make_shared<GameData>();
    auto store = gameData->getItemStoreForEdition();
    ASSERT_TRUE(store->addItem(std::make_shared<Item>(
        ItemCreationInfo{"ite001", "Key", "items", 0, ""})));
    ASSERT_TRUE(store->addItem(std::make_shared<ArmorItem>(
        ArmorItemCreationInfo{{"arm001", "Helmet", "items", 1, ""}, 1.0F, ArmorBodyPart::Head})));

    const InventoryItemPickerFormController itemsOnly(gameData, "", {ItemType::Item});
    EXPECT_EQ((std::set<std::string>{"Item"}), itemsOnly.getItemCategories());
    EXPECT_TRUE(itemsOnly.getItemsFromCategory("Armor").empty());

    const InventoryItemPickerFormController itemsAndArmor(gameData, "", {ItemType::Item, ItemType::Armor});
    EXPECT_EQ((std::set<std::string>{"Armor", "Item"}), itemsAndArmor.getItemCategories());
    const auto items = itemsAndArmor.getItemsFromCategory("Item");
    const auto armor = itemsAndArmor.getItemsFromCategory("Armor");
    ASSERT_EQ(items.size(), 1);
    ASSERT_EQ(armor.size(), 1);
    EXPECT_EQ(items.front().id, "ite001");
    EXPECT_EQ(armor.front().id, "arm001");
}

} // namespace mapeditor::controllers::test
