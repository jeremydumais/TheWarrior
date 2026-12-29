#pragma once

#include <qicon.h>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "gameData.hpp"
#include "itemType.hpp"

namespace mapeditor::controllers {

class InventoryItemPickerFormController {
 public:
    struct ItemListDisplay {
        std::string id;
        std::string name;
        std::string description;
    };
    InventoryItemPickerFormController(const std::shared_ptr<thewarrior::models::GameData> &gameData,
                                          const std::string &resourcesPath,
                                      std::set<thewarrior::models::ItemType> allowedItemTypes);
    const std::string &getResourcesPath() const;
    std::set<std::string> getItemCategories() const;
    std::vector<ItemListDisplay> getItemsFromCategory(const std::string &categoryName) const;
    std::map<std::string, QIcon> getIconsFromItemIds(const std::vector<std::string> &itemIds,
                                                     const std::string &resourcesPath) const;

 private:
    std::shared_ptr<thewarrior::models::GameData> m_gameData;
    std::string m_resourcesPath;
    std::set<thewarrior::models::ItemType> m_allowedItemTypes;
};

}  // namespace mapeditor::controllers
