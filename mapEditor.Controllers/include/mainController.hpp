#pragma once

#include <memory>
#include <string>
#include <vector>
#include <boost/serialization/access.hpp>
#include "configurationManager.hpp"
#include "gameData.hpp"
#include "gameMap.hpp"
#include "glComponentController.hpp"
#include "merchantInventoryDTO.hpp"
#include "monsterZoneDTO.hpp"
#include "npcDTO.hpp"
#include "textureDTO.hpp"
#include "types.hpp"

namespace mapeditor::controllers {

class MainController {
 public:
    MainController();
    const std::string &getLastError() const;
    std::shared_ptr<thewarrior::models::GameMap> getMap() const;
    const std::string &getExecutablePath() const;
    const std::string &getResourcesPath() const;
    const std::string &getUserConfigFolder() const;
    const std::vector<thewarrior::models::Texture>& getTextures() const;
    const std::shared_ptr<ContainerOfMonsterStore> &getMonsterStores() const;
    const std::shared_ptr<thewarrior::models::GameData> &getGameData() const;
    bool canDisableCanSteppedOnForSelectedTiles() const;
    void setGLComponentController(GLComponentController *controller);
    bool createMap(unsigned int width, unsigned int height);
    void saveMap(const std::string &filePath);
    void initializeExecutablePath();
    void initializeResourcesPath();
    void initializeUserConfigFolder(const std::string &organizationName,
                                    const std::string &applicationName);
    bool loadConfigurationFile();
    bool saveConfigurationFile();
    bool addTexture(const commoneditor::ui::TextureDTO &textureDTO);
    bool replaceTexture(const std::string &name, const commoneditor::ui::TextureDTO &textureInfo);
    bool removeTexture(const std::string &name);
    void replaceTilesTextureName(const std::string &oldName, const std::string &newName);
    bool addMonsterZone(const MonsterZoneDTO &monsterZoneDTO);
    bool replaceMonsterZone(const std::string &name, const MonsterZoneDTO &monsterZoneDTO);
    bool removeMonsterZone(const std::string &name);
    bool loadGameData();
    bool loadConfiguredMonsterStores();
    bool addNPC(const NPCDTO &npcDTO);
    bool replaceNPC(const std::string &id, const NPCDTO &npcDTO);
    bool removeNPC(const std::string &id);
    bool addMerchantInventory(const MerchantInventoryDTO &merchantInventoryDTO);
    bool replaceMerchantInventory(const std::string &name, const MerchantInventoryDTO &merchantInventoryDTO);
    bool removeMerchantInventory(const std::string &name);
    std::vector<std::string> getRecentMapsFromConfig() const;
    bool addNewRecentMap(const std::string &filePath);
    bool getDisplayGridConfigState() const;
    bool setDisplayGridConfigState(bool value);
    bool getDisplayNPCsConfigState() const;
    bool setDisplayNPCsConfigState(bool value);
    std::string getThemeConfigValue() const;
    bool setThemeConfigValue(const std::string &theme);
    bool getDisplayEditorsMapConfigState() const;
    bool setDisplayEditorsMapConfigState(bool value);
    bool getDisplayEditorsTextureSelectionState() const;
    bool setDisplayEditorsTextureSelectionState(bool value);
    bool getDisplayEditorsDebuggingInfoState() const;
    bool setDisplayEditorsDebuggingInfoState(bool value);
    bool getDisplayToolbarsNPCWanderingZoneState() const;
    bool setDisplayToolbarsNPCWanderingZoneState(bool value);
    bool getDisplayToolbarsMonsterZoneState() const;
    bool setDisplayToolbarsMonsterZoneState(bool value);
    bool setCustomKey(const std::string &path, const std::string &s);

 private:
    friend class boost::serialization::access;
    std::string m_lastError;
    std::string m_executablePath;
    std::string m_resourcesPath;
    std::string m_userConfigFolder;
    std::string m_configFilename;
    std::unique_ptr<thewarrior::storage::ConfigurationManager> m_configManager = nullptr;
    GLComponentController *m_glComponentController = nullptr;
    std::shared_ptr<thewarrior::models::GameMap> m_map = nullptr;
    std::shared_ptr<thewarrior::models::GameData> m_gameData = nullptr;
    std::shared_ptr<ContainerOfMonsterStore> m_monsterStores = nullptr;
};

}  // namespace mapeditor::controllers
