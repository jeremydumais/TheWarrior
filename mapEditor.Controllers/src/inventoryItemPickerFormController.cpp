#include <map>
#include <memory>
#include <set>
#include <ranges>
#include <string>
#include <utility>
#include <vector>
#include "inventoryItemPickerFormController.hpp"
#include "item.hpp"
#include "itemIconProvider.hpp"
#include "itemType.hpp"

using thewarrior::models::ItemType;

namespace mapeditor::controllers {

InventoryItemPickerFormController::InventoryItemPickerFormController(const std::shared_ptr<thewarrior::models::GameData> &gameData,
                                        const std::string &resourcesPath,
                                        std::set<ItemType> allowedItemTypes)
: m_gameData(gameData),
  m_resourcesPath(resourcesPath),
  m_allowedItemTypes(std::move(allowedItemTypes)) {}

const std::string &InventoryItemPickerFormController::getResourcesPath() const {
    return m_resourcesPath;
}

std::set<std::string> InventoryItemPickerFormController::getItemCategories() const {
    std::set<std::string> categoriesFound {};
    const auto &itemStore = m_gameData->getItemStore();

    for (const auto &item : itemStore.getItems()) {
        const auto itemType = item->getType();
        if (m_allowedItemTypes.contains(itemType)) {
            categoriesFound.insert(itemTypeToString(itemType));
        }
    }
    return categoriesFound;
}

std::vector<InventoryItemPickerFormController::ItemListDisplay> InventoryItemPickerFormController::getItemsFromCategory(const std::string &categoryName) const
{
    const auto &itemStore = m_gameData->getItemStore();

    std::vector<ItemListDisplay> retval {};
    auto itemType = thewarrior::models::itemTypeFromString(categoryName);
    if (itemType && m_allowedItemTypes.contains(*itemType)) {
        auto items = itemStore.getItems();
        auto filterByItemType = [itemType](const auto &item) { return item->getType() == itemType.value(); };
        auto createItemListDisplay = [](const auto &item) { return ItemListDisplay { item->getId(),
                                                                                     item->getName(),
                                                                                     item->getOptionalDescription() }; };
        std::ranges::transform(items | std::views::filter(filterByItemType),
                               std::back_inserter(retval),
                               createItemListDisplay);
    }
    return retval;
}

std::map<std::string, QIcon> InventoryItemPickerFormController::getIconsFromItemIds(const std::vector<std::string> &itemIds,
                                                                                         const std::string &resourcesPath) const {
    const auto &itemStore = m_gameData->getItemStore();
    return ItemIconProvider::getIconsFromItemIds(itemStore, itemIds, resourcesPath);
}


}  // namespace mapeditor::controllers
