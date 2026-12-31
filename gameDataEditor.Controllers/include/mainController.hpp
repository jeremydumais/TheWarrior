#pragma once

#include "gameData.hpp"
#include "itemStore.hpp"
#include "spellStore.hpp"
#include "../../commonEditor.UI/include/textureDTO.hpp"
#include "textureContainer.hpp"
#include <qicon.h>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <variant>
#include <vector>

namespace gamedataeditor::controllers {

struct WeaponListFields {
    std::string bodyPart;
    float attackGain;
};

struct ArmorListFields {
    std::string bodyPart;
    float defenseGain;
};

struct StatsItemListFields {
    std::string statChanging;
    float gain;
    bool limitOfOneApplied;
    unsigned int durationInTurns;
};

using ItemSpecificListFields =
    std::variant<
        std::monostate,
        WeaponListFields,
        ArmorListFields,
        StatsItemListFields>;

struct ItemListDisplay {
    std::string id;
    std::string name;
    unsigned int defaultBuyPrice;
    unsigned int defaultSellPrice;
    ItemSpecificListFields specificFields;
    std::string description;
};

struct ItemMapReference {
    std::string mapName;
    std::string source;
};

class MainController {
 public:
    MainController() = default;
    const thewarrior::models::ItemStore &getItemStore() const;
    std::shared_ptr<thewarrior::models::ItemStore> getItemStoreForEdition();
    std::unique_ptr<commoneditor::ui::TextureDTO> getItemStoreTexture();
    const thewarrior::models::SpellStore &getSpellStore() const;
    std::shared_ptr<thewarrior::models::SpellStore> getSpellStoreForEdition();
    const std::string &getLastError() const;
    std::set<std::string> getItemCategories() const;
    std::vector<ItemListDisplay> getItemsFromCategory(const std::string &categoryName) const;
    std::optional<thewarrior::models::ItemType> getItemTypeFromCategoryName(const std::string &categoryName) const;
    std::optional<thewarrior::models::ItemType> getItemTypeFromItemId(const std::string &id) const;
    std::map<std::string, QIcon> getIconsFromItemIds(std::vector<std::string> itemIds,
                                                     const std::string &resourcesPath) const;
    const std::vector<gamedataeditor::controllers::ItemMapReference> &getItemMapReferencesAfterDeletionAttempt() const;
    void setResourcesPath(const std::string &resourcesPath);
    bool loadOrCreateGameData();
    bool saveGameData();
    bool isDirty() const;
    bool deleteItem(const std::string &id);
    bool deleteSpell(const std::string &id);
 private:
    std::string m_resourcesPath;
    std::string m_gameDataFilePath;
    std::shared_ptr<thewarrior::models::GameData> m_gameData;
    std::vector<gamedataeditor::controllers::ItemMapReference> m_itemMapReferences;
    std::string m_lastError;
    std::string m_savedGameData;
    std::string serializeGameData() const;
    std::vector<ItemMapReference> findItemMapReferences(const std::string &id) const;
};

} // namespace gamedataeditor::controllers
