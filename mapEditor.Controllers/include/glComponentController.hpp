#pragma once

#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>
#include <boost/optional/optional.hpp>
#include "gameData.hpp"
#include "gameMap.hpp"
#include "mapTile.hpp"
#include "mapTileDTO.hpp"
#include "merchantInventoryDTO.hpp"
#include "monsterZoneDTO.hpp"
#include "npcDTO.hpp"
#include "point.hpp"
#include "textureDTO.hpp"

namespace mapeditor::controllers {

using OptMonsterZoneDTOConst = std::optional<const mapeditor::controllers::MonsterZoneDTO>;
using OptNPCDTOConst = std::optional<const mapeditor::controllers::NPCDTO>;

class GLComponentController {
 public:
    GLComponentController();
    virtual ~GLComponentController() = default;
    std::shared_ptr<thewarrior::models::GameMap> getMap() const;
    const std::string &getLastError() const;
    const std::string &getMapMusicFileName() const;
    std::shared_ptr<thewarrior::models::GameData> getGameData() const;
    int getBattleLandscapeTextureIndex() const;
    std::vector<thewarrior::models::MapTile *> getCurrentMapTiles();
    std::vector<MapTileDTO> getSelectedMapTiles() const;
    const std::set<int> &getSelectedMapTilesIndices() const;
    std::vector<std::string> getAlreadyUsedTextureNames() const;
    virtual std::vector<std::string> getAlreadyUsedMonsterZoneNames() const;
    bool isUseOnlyOneMonsterZone() const;
    std::vector<std::string> getAlreadyUsedNPCIds() const;
    std::vector<std::string> getAlreadyUsedMerchantInventoryNames() const;
    bool isTextureUsedInMap(const std::string &name);
    bool isTextureUsedByNPCs(const std::string &name);
    bool isShrinkMapImpactAssignedTiles(int offsetLeft,
                                        int offsetTop,
                                        int offsetRight,
                                        int offsetBottom) const;
    virtual std::vector<mapeditor::controllers::MonsterZoneDTO> getMonsterZones() const;
    virtual OptMonsterZoneDTOConst getMonsterZoneByName(const std::string &name) const;
    std::vector<mapeditor::controllers::NPCDTO> getNPCs() const;
    OptNPCDTOConst getNPCById(const std::string &name) const;
    std::vector<mapeditor::controllers::MerchantInventoryDTO> getMerchantInventories() const;
    std::optional<std::reference_wrapper<MerchantInventoryDTO>> getMerchantInventoryByName(const std::string &name) const;

    bool canDisableCanSteppedOnForSelectedTiles() const;
    boost::optional<thewarrior::models::Point<int>> getCoordFromSingleSelectedTile() const;
    size_t getHistoryCurrentIndex() const;
    size_t getHistoryCount() const;
    const std::vector<thewarrior::models::MapTile> &getClipboard() const;
    const std::set<int> &getClipboardSelectedTileIndices() const;
    void setCurrentMap(std::shared_ptr<thewarrior::models::GameMap> map);
    void selectTilesForEditing(const std::set<int> &indices);
    void resizeMap(int offsetLeft,
            int offsetTop,
            int offsetRight,
            int offsetBottom);
    void setMapMusicFilename(const std::string &filename);
    void setMapBattleLandscapeTextureIndex(int index);
    void setGameData(const std::shared_ptr<thewarrior::models::GameData> &gameData);
    void setLastSelectedTexture(const std::string &name, int index);
    void setLastSelectedObject(const std::string &name, int index);
    void clearLastSelectedTexture();
    void clearLastSelectedObject();
    void setLastSelectedMonsterZone(int index);
    void clearLastSelectedMonsterZone();
    void unselectMapTiles();
    void clearEditHistory();
    void undo();
    void redo();
    void copySelectionInClipboard();
    void pushCurrentStateToHistory();
    void applyTexture();
    void applyObject();
    void applyCanStep(bool value);
    bool applyDenyZone(const std::string &eventStr);
    void clearDenyZones();
    void applyMonsterZone();
    void clearMonsterZone();
    bool applyNPCWanderingZone(const std::string &selectedNPCId);
    bool clearNPCWanderingZone(const std::string &selectedNPCId);
    bool addTexture(const commoneditor::ui::TextureDTO &textureDTO);
    bool replaceTexture(const std::string &name, const commoneditor::ui::TextureDTO &textureDTO);
    bool removeTexture(const std::string &name);
    bool addMonsterZone(const MonsterZoneDTO &monsterZoneDTO);
    bool replaceMonsterZone(const std::string &name, const MonsterZoneDTO &monsterZoneDTO);
    bool removeMonsterZone(const std::string &name);
    bool setUseOnlyOneMonsterZone(bool value);
    bool addNPC(const NPCDTO &npcDTO);
    bool replaceNPC(const std::string &id, const NPCDTO &npcDTO);
    bool removeNPC(const std::string &id);
    bool addMerchantInventory(const MerchantInventoryDTO &merchantInventoryDTO);
    bool replaceMerchantInventory(const std::string &name, const MerchantInventoryDTO &merchantInventoryDTO);
    bool removeMerchantInventory(const std::string &name);

 private:
    std::shared_ptr<thewarrior::models::GameMap> m_map;
    std::vector<thewarrior::models::MapTile *> m_currentMapTiles;
    std::shared_ptr<thewarrior::models::GameData> m_gameData;
    std::set<int> m_selectedIndices;
    std::vector<std::shared_ptr<thewarrior::models::GameMap>> m_editHistory;
    size_t m_historyCurrentIndex;
    std::vector<thewarrior::models::MapTile> m_clipboard;
    std::set<int> m_clipboardSelectedIndices;
    std::string m_lastError;
    std::string m_lastSelectedTextureName;
    std::string m_lastSelectedObjectName;
    int m_lastSelectedTextureIndex;
    int m_lastSelectedObjectIndex;
    int m_lastSelectedMonsterZoneIndex;
    mutable std::optional<MerchantInventoryDTO> m_merchantInventoryDTO;
    void replaceTilesTextureName(const std::string &oldName, const std::string &newName);
};

}  // namespace mapeditor::controllers
