#include <fmt/format.h>
#include <algorithm>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <qpixmap.h>
#include <QSaveFile>
#include <ranges>
#include <set>
#include <stdexcept>
#include <variant>
#include <sstream>
#include <boost/archive/binary_oarchive.hpp>
#include <boost/variant/get.hpp>
#include "mainController.hpp"
#include "armorItem.hpp"
#include "conversationScenario.hpp"
#include "gameData.hpp"
#include "gameDataStorage.hpp"
#include "itemStore.hpp"
#include "itemStoreStorage.hpp"
#include "gameMapStorage.hpp"
#include "openChestActionPropertiesConverter.hpp"
#include "manageItemController.hpp"
#include "spellStore.hpp"
#include "statsItem.hpp"
#include "textureDTO.hpp"
#include "textureUtils.hpp"
#include "weaponItem.hpp"


using namespace commoneditor::ui;
using namespace thewarrior::models;
using namespace thewarrior::storage;

namespace gamedataeditor::controllers {

const ItemStore &MainController::getItemStore() const {
    return m_gameData->getItemStore();
}

std::shared_ptr<ItemStore> MainController::getItemStoreForEdition() {
    return m_gameData->getItemStoreForEdition();
}

const thewarrior::models::SpellStore &MainController::getSpellStore() const {
    return m_gameData->getSpellStore();
}

std::shared_ptr<SpellStore> MainController::getSpellStoreForEdition() {
    return m_gameData->getSpellStoreForEdition();
}

std::unique_ptr<commoneditor::ui::TextureDTO> MainController::getItemStoreTexture() {
    const auto &itemStore = m_gameData->getItemStore();
    const auto &textureContainer = itemStore.getTextureContainer();
    if (textureContainer.getCount() == 0) {
        return nullptr;
    }
    auto textureInfo =  textureContainer.getTextures().begin()->getTextureInfo();
    return std::make_unique<commoneditor::ui::TextureDTO>(TextureUtils::TextureInfoToTextureDTO(textureInfo));
}

const std::string &MainController::getLastError() const { return m_lastError; }

std::set<std::string> MainController::getItemCategories() const {
    std::set<std::string> categoriesFound{};
    auto items = m_gameData->getItemStore().getItems();
    std::transform(items.begin(), items.end(),
                   std::inserter(categoriesFound, categoriesFound.begin()),
                   [](std::shared_ptr<Item> item) {
                       return itemTypeToString(item->getType());
                   });
    return categoriesFound;
}

std::vector<ItemListDisplay>
MainController::getItemsFromCategory(const std::string &categoryName) const {
    std::vector<ItemListDisplay> retval{};
    auto itemType = itemTypeFromString(categoryName);
    if (itemType.has_value()) {
        auto items = m_gameData->getItemStore().getItems();
        auto filterByItemType = [itemType](const auto &item) {
            return item->getType() == itemType.value();
        };
        auto createItemListDisplay = [type =
                                          itemType.value()](const auto &item) {
            ItemSpecificListFields specificFields = std::monostate();
            switch (type) {
            case ItemType::Weapon: {
                const auto weapon = std::static_pointer_cast<WeaponItem>(item);
                specificFields =
                    WeaponListFields {
                        WeaponItem::getBodyPartAsString(weapon->getSlotInBodyPart()),
                        weapon->getAttackGain(), 
                    };
                break;
            }
            case ItemType::Armor: {
                const auto armor = std::static_pointer_cast<ArmorItem>(item);
                specificFields = ArmorListFields{
                    ArmorItem::getBodyPartAsString(armor->getSlotInBodyPart()),
                    armor->getDefenseGain(),
                };
                break;
            }
            case ItemType::StatsItem: {
                const auto statsItem =
                    std::static_pointer_cast<StatsItem>(item);
                const std::string statChanging =
                    [stat = statsItem->getStatChanging()] {
                        switch (stat) {
                        case Stats::Vitality:
                            return std::string("Vitality");
                        case Stats::Strength:
                            return std::string("Strength");
                        case Stats::Endurance:
                            return std::string("Endurance");
                        }
                        return std::string();
                    }();
                specificFields =
                    StatsItemListFields{
                        statChanging, statsItem->getGain(),
                        statsItem->getLimitOfOneApplied(),
                        statsItem->getDurationInTurn(),
                    };
                break;
            }
            case ItemType::Item:
                break;
            }
            return ItemListDisplay{
                .id = item->getId(),
                .name = item->getName(),
                .defaultBuyPrice = item->getDefaultBuyPrice(),
                .defaultSellPrice = item->getDefaultSellPrice(),
                .specificFields = std::move(specificFields),
                .description = item->getOptionalDescription(),
            };
        };
        std::ranges::transform(items | std::views::filter(filterByItemType),
                               std::back_inserter(retval),
                               createItemListDisplay);
    }
    return retval;
}

std::optional<ItemType> MainController::getItemTypeFromCategoryName(
    const std::string &categoryName) const {
    return itemTypeFromString(categoryName);
}

std::optional<ItemType>
MainController::getItemTypeFromItemId(const std::string &id) const {
    auto item = m_gameData->getItemStore().findItem(id);
    if (item != nullptr) {
        return item->getType();
    }
    return std::nullopt;
}

std::map<std::string, QIcon>
MainController::getIconsFromItemIds(std::vector<std::string> itemIds,
                                    const std::string &resourcesPath) const {
    std::map<std::string, QIcon> retval;
    std::map<std::string, std::shared_ptr<QPixmap>> textures;

    for (const auto &itemId : itemIds) {
        // Find the item in the item store
        const auto &item = m_gameData->getItemStore().findItem(itemId);
        if (item) {
            // Find the texture in the loaded pixmap collection
            const auto &textureName = item->getTextureName();
            auto textureIter = std::find_if(
                textures.begin(), textures.end(),
                [textureName](
                    const std::pair<std::string, std::shared_ptr<QPixmap>>
                        texturePixmap) {
                    return texturePixmap.first == textureName;
                });
            std::shared_ptr<QPixmap> pixmap = nullptr;
            // Find the texture
            auto texture = m_gameData->getItemStore()
                               .getTextureContainer()
                               .getTextureByName(item->getTextureName());
            if (texture.has_value()) {
                // If not found, load it
                if (textureIter == textures.end()) {
                    auto completeTexturePath =
                        fmt::format("{0}/textures/{1}", resourcesPath,
                                    texture->get().getFilename());
                    pixmap = std::make_shared<QPixmap>(
                        QString(completeTexturePath.c_str()));
                    textures.insert({textureName, pixmap});
                } else {
                    pixmap = textureIter->second;
                }

                if (pixmap) {
                    auto iconPixmap =
                        TextureUtils::getTextureTileImageFromTexture(
                            pixmap.get(), item->getTextureIndex(),
                            texture.value());
                    retval.insert({itemId, QIcon(iconPixmap)});
                }
            }
        }
    }
    return retval;
}

const std::vector<gamedataeditor::controllers::ItemMapReference> &MainController::getItemMapReferencesAfterDeletionAttempt() const {
    return m_itemMapReferences;
}

void MainController::setResourcesPath(const std::string &resourcesPath) {
    m_resourcesPath = resourcesPath;
}

bool MainController::loadOrCreateGameData() {
    m_gameDataFilePath = fmt::format("{}/gamedata/gameData.gdt", m_resourcesPath);
    try {
        const std::filesystem::path gameDataPath(m_gameDataFilePath);
        if (!std::filesystem::exists(gameDataPath)) {
            std::filesystem::create_directories(gameDataPath.parent_path());
            GameDataStorage storage;
            const auto legacyItemStoreFilePath = fmt::format("{}/items/itemstore.itm", m_resourcesPath);
            m_gameData = std::make_shared<GameData>();
            if (std::filesystem::exists(legacyItemStoreFilePath)) {
                ItemStoreStorage itemStoreStorage;
                auto itemStoreTemp = std::make_shared<ItemStore>();
                itemStoreStorage.loadItemStore(legacyItemStoreFilePath,
                                               itemStoreTemp);
                m_gameData->setItemStore(*itemStoreTemp);
            } else {
                m_lastError = "The gamedata.gdt doesn't exist and cannot be created because the legacy items/itemstore.itm cannot be found.";
                return false;
            }
            storage.saveGameData(m_gameDataFilePath, m_gameData);
        } else {
            GameDataStorage storage;
            m_gameData = std::make_shared<GameData>();
            storage.loadGameData(m_gameDataFilePath, m_gameData);
        }
        m_savedGameData = serializeGameData();
        return true;
    } catch (const std::exception &err) {
        m_lastError = err.what();
        return false;
    }
}

std::string MainController::serializeGameData() const {
    std::ostringstream stream;
    {
        boost::archive::binary_oarchive archive(stream);
        archive << *m_gameData;
    }
    return stream.str();
}

bool MainController::isDirty() const {
    return m_gameData != nullptr && serializeGameData() != m_savedGameData;
}

bool MainController::saveGameData() {
    if (m_gameData == nullptr || m_gameDataFilePath.empty()) {
        m_lastError = "No game data is loaded.";
        return false;
    }
    try {
        auto snapshot = serializeGameData();
        // Commit the same binary representation atomically so a failed write
        // leaves the previously saved game data intact.
        QSaveFile file(QString::fromStdString(m_gameDataFilePath));
        const auto size = static_cast<qint64>(snapshot.size());
        if (!file.open(QIODevice::WriteOnly) ||
            file.write(snapshot.data(), size) != size || !file.commit()) {
            m_lastError = fmt::format("Unable to save the game data {}: {}",
                                     m_gameDataFilePath, file.errorString().toStdString());
            return false;
        }
        m_savedGameData = std::move(snapshot);
        return true;
    } catch (const std::exception &err) {
        m_lastError = err.what();
        return false;
    }
}

std::vector<ItemMapReference> MainController::findItemMapReferences(const std::string &id) const {
    std::vector<ItemMapReference> references;
    const auto mapsPath = std::filesystem::path(m_resourcesPath) / "maps";
    if (!std::filesystem::exists(mapsPath)) {
        throw std::runtime_error("Unable to find the maps folder");
    }
    std::vector<std::filesystem::path> mapFiles;
    for (const auto &entry : std::filesystem::directory_iterator(mapsPath)) {
        if (entry.is_regular_file() && entry.path().extension() == ".map") {
            mapFiles.push_back(entry.path());
        }

    }
    std::sort(mapFiles.begin(), mapFiles.end());
    for (const auto &file : mapFiles) {
        auto map = std::make_shared<GameMap>(1, 1);
        GameMapStorage storage;
        storage.loadMap(file.string(), map);
        const auto mapName = file.stem().string();
        const auto addConversationReferences = [&](const ConversationScenario &scenario,
                                                   const std::string &source) {
            for (const auto &node : scenario.getNodes()) {
                const auto *action = boost::get<ConversationAction>(&node.getContent());
                const auto *reward = action ? boost::get<RewardAction>(action) : nullptr;
                const auto *item = reward ? boost::get<ItemReward>(&reward->reward) : nullptr;
                if (item && item->itemId == id) {
                    references.push_back({mapName, fmt::format(
                        "{} conversation '{}', reward node '{}'", source, scenario.getId(), node.getId())});
                }
            }
        };
        
        // Look for item id reference in Merchant inventories
        for (const auto &inventory : map->getMerchantInventories()) {
            if (std::find(inventory.getItemIds().begin(), inventory.getItemIds().end(), id) !=
                inventory.getItemIds().end()) {
                references.push_back({mapName, fmt::format("Merchant inventory '{}'", inventory.getName())});
            } else if (inventory.getPriceOverridebyItemId(id).has_value()) {
                references.push_back({mapName, fmt::format("Price override in merchant inventory '{}'",
                                                           inventory.getName())});
            }
        }

        // Look for item id reference in conversation reward items
        for (const auto &npc : map->getNPCs()) {
            for (const auto &scenario : npc.getConversationScenarios()) {
                addConversationReferences(scenario, fmt::format("NPC '{}'", npc.getId()));
            }
        }

        // Look for item id reference in treasure chest
        const auto &tiles = map->getTiles();
        for (std::size_t y = 0; y < tiles.size(); ++y) {
            for (std::size_t x = 0; x < tiles[y].size(); ++x) {
                for (const auto &trigger : tiles[y][x].getTriggers()) {
                    if (const auto *scenario = trigger.getConversationScenario()) {
                        addConversationReferences(*scenario, fmt::format("Tile at cell ({}, {})", x, y));
                    }
                    if (trigger.getAction() != MapTileTriggerAction::OpenChest) {
                        continue;
                    }
                    const auto chest = OpenChestActionPropertiesConverter::fromMap(trigger.getActionProperties());
                    if (chest.getContentType() == ChestContentType::Item && chest.getItemId() == id) {
                        references.push_back({mapName, fmt::format("Treasure chest at cell ({}, {})", x, y)});
                    }
                }
            }
        }
    }
    return references;
}

bool MainController::deleteItem(const std::string &id) {
    m_itemMapReferences.clear();
    try {
        m_itemMapReferences = findItemMapReferences(id);
    } catch (const std::exception &err) {
        m_lastError = err.what();
        return false;
    }
    if (!m_itemMapReferences.empty()) {
        m_lastError = fmt::format("Unable to delete the item {} because it is referenced by a game map.", id);
        return false;
    }
    auto itemStore = m_gameData->getItemStoreForEdition();
    if (!itemStore->removeItem(id)) {
        m_lastError = fmt::format("Unable to delete the item {}", id);
        return false;
    }
    return true;
}

bool MainController::deleteSpell(const std::string &id) {
    auto spellStore = m_gameData->getSpellStoreForEdition();
    if (!spellStore->removeSpell(id)) {
        m_lastError = fmt::format("Unable to delete the spell {}", id);
        return false;
    }
    return true;
}

} // namespace gamedataeditor::controllers
