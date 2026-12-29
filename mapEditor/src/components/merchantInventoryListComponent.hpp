#pragma once

#include <QtWidgets/QTableWidget>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QWidget>
#include <qcheckbox.h>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "gameData.hpp"
#include "glComponentController.hpp"
#include "mainForm_GLComponent.hpp"
#include "merchantInventory.hpp"
#include "merchantInventoryDTO.hpp"
#include "merchantInventoryListComponentController.hpp"
#include "qTableWidgetKeyPressWatcher.h"
#include "ui_merchantInventoryListComponent.h"

class MerchantInventoryListComponent : public QWidget {
    Q_OBJECT

 public:
    MerchantInventoryListComponent(QWidget *parent,
            MainForm_GLComponent *glComponent,
            mapeditor::controllers::GLComponentController *glComponentController);
    void initializeUIObjects();
    void connectUIActions();
    void refreshMerchantInventories();
    void disableFieldsChangeEvent();
    void enableFieldsChangeEvent();
    void setGameData(const std::shared_ptr<thewarrior::models::GameData> &gameData);
    void setResourcesPath(const std::string &resourcesPath);
    void refreshGameDataAvailability();
 signals:
    void merchantInventoryAdded(mapeditor::controllers::MerchantInventoryDTO merchantInventoryDTO);
    void merchantInventoryUpdated(const std::string &name, mapeditor::controllers::MerchantInventoryDTO merchantInventoryDTO);
    void merchantInventoryDeleted(const std::string &name);

 private:
    Ui::MerchantInventoryListComponent ui;
    mapeditor::controllers::MerchantInventoryListComponentController m_controller;
    std::string m_resourcesPath;
    QTableWidgetKeyPressWatcher tableWidgetMerchantInventoryKeyWatcher;
    MainForm_GLComponent *m_glComponent;
    bool m_disableFieldsChangedEvent = false;
    void onPushButtonAddMerchantInventory(thewarrior::models::MerchantInventoryType inventoryType);
    void onPushButtonEditMerchantInventoryClick();
    void onPushButtonDeleteMerchantInventoryClick();
    void onTableWidgetMerchantInventoryKeyPressEvent(int key, int row, int column);
    std::optional<std::string> getSelectedMerchantInventoryName() const;
};
