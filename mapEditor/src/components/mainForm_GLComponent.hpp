#pragma once

#include <QtWidgets/QWidget>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include "gameMap.hpp"
#include "../mapOpenGLWidget.hpp"
#include "gameData.hpp"
#include "glComponentController.hpp"
#include "mapTile.hpp"
#include "mapView.hpp"
#include "mapTileDTO.hpp"
#include "monsterZoneDTO.hpp"
#include "pickerToolSelection.hpp"
#include "point.hpp"
#include "selectionMode.hpp"


class MainForm_GLComponent : public QWidget {
    Q_OBJECT

 public:
    MainForm_GLComponent();
    mapeditor::controllers::GLComponentController *getControllerPtr();
    void initializeUIObjects(MapOpenGLWidget *glWidget);
    void connectUIActions();
    const std::string &getLastError() const;
    const std::string &getResourcesPath() const;
    SelectionMode getSelectionMode() const;
    unsigned int getMapWidth() const;
    unsigned int getMapHeight() const;
    const std::string &getMapMusicFilename() const;
    int getBattleLandscapeTextureIndex() const;
    size_t getHistoryCurrentIndex() const;
    size_t getHistoryCount() const;
    bool isClipboardEmpty() const;
    void setCurrentMap(const std::shared_ptr<thewarrior::models::GameMap> &map);
    void setResourcesPath(const std::string &path);
    void setGameData(const std::shared_ptr<thewarrior::models::GameData> &gameData);
    void setSelectionMode(SelectionMode mode);
    void restorePreviousSelectionMode();
    void setMapFocus();
    void setMapView(MapView view);
    std::vector<mapeditor::controllers::MapTileDTO> getCurrentMapTiles();
    bool isSelectedMapTiles() const;
    void setLastSelectedTexture(const std::string &name, int index);
    void setLastSelectedObject(const std::string &name, int index);
    void clearLastSelectedTexture();
    void clearLastSelectedObject();
    void setLastSelectedMonsterZone(int index);
    void clearLastSelectedMonsterZone();
    void setLastSelectedNPC(const std::string &npcName);
    void clearLastSelectedNPC();
    void stopAutoUpdate();
    void startAutoUpdate();
    void resetMapMovePosition();
    void updateGL();
    const std::vector<thewarrior::models::Texture> &getTextures() const;
    std::optional<std::reference_wrapper<const thewarrior::models::Texture>> getTextureByName(const std::string &name) const;
    std::vector<std::string> getAlreadyUsedTextureNames() const;
    bool isTextureUsedInMap(const std::string &name);
    bool isTextureUsedByNPCs(const std::string &name);
    void reloadTextures();
    bool isShrinkMapImpactAssignedTiles(int offsetLeft,
            int offsetTop,
            int offsetRight,
            int offsetBottom) const;
    void resizeMap(int offsetLeft,
            int offsetTop,
            int offsetRight,
            int offsetBottom);
    void setMapMusicFilename(const std::string &filename);
    void setBattleLandscapeTextureIndex(int index);
    std::vector<mapeditor::controllers::MonsterZoneDTO> getMonsterZones() const;
    mapeditor::controllers::OptMonsterZoneDTOConst getMonsterZoneByName(const std::string &name) const;
    std::vector<std::string> getAlreadyUsedMonsterZoneNames() const;
    bool isUseOnlyOneMonsterZone() const;
    void clearEditHistory();
    void pushCurrentStateToHistory();
    void undo();
    void redo();
    void copySelectionInClipboard();
    void pasteClipboard();
    void applyTexture();
    void applyObject();
    void applyCanStep(bool value);
    void addMoveDenyTrigger(const std::string &event);
    void clearMoveDenyTriggers();
    void applyMonsterZone();
    void clearMonsterZone();
    bool setUseOnlyOneMonsterZone(bool value);
    void setNPCSpawnPositionPickerMode(bool value);
    bool applyNPCWanderingZone();
    bool clearNPCWanderingZone();

 signals:
    void tileSelected(std::vector<mapeditor::controllers::MapTileDTO> tiles);
    void tileUnselected();
    void tilePropsChanged();
    void tileTriggerChanged();
    void pickerToolTileSelected(const PickerToolSelection &selection);
    void editHistoryChanged();
    void clipboardChanged();
    void zoomChanged(int zoomPercentage);
    void textureStampPreviewChanged(bool active);
    void npcSpawnPositionPickerModeChanged(bool enabled);
    void npcSpawnPositionPickerTileSelected(const thewarrior::models::Point<> &position);


 private:
    MapOpenGLWidget *m_glWidget;
    mapeditor::controllers::GLComponentController m_controller;
    std::string m_lastError;
    void onTileClicked(const std::set<int> &tileIndices, int, int);
    void onPickerToolTileSelected(const PickerToolSelection &selection);
    void onNPCSpawnPositionPickerToolTileSelected(const thewarrior::models::MapTile &tile,
                                                  const thewarrior::models::Point<> &position);
    void onNPCSpawnPositionPickerToolCanceled();
    void onZoomChanged(int zoomPercentage);
    void onClipboardPasted();
    void onTextureStampPreviewChanged(bool active);
};
