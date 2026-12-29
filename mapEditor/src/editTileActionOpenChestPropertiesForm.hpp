#ifndef MAPEDITOR_SRC_EDITTILEACTIONOPENCHESTPROPERTIESFORM_HPP_
#define MAPEDITOR_SRC_EDITTILEACTIONOPENCHESTPROPERTIESFORM_HPP_

#include "ui_editTileActionOpenChestPropertiesForm.h"
#include "gameData.hpp"
#include <map>
#include <string>

class EditTileActionOpenChestPropertiesForm : public QDialog {
Q_OBJECT

 public:
    explicit EditTileActionOpenChestPropertiesForm(QWidget *parent,
            const std::map<std::string, std::string> &properties,
            const std::shared_ptr<thewarrior::models::GameData> &gameData,
            const std::string &resourcesPath);
    ~EditTileActionOpenChestPropertiesForm() override = default;
    const std::map<std::string, std::string> &getUpdatedProperties() const;

 private:
    Ui::editTileActionOpenChestPropertiesFormClass ui;
    std::map<std::string, std::string> m_properties;
    std::shared_ptr<thewarrior::models::GameData> m_gameData;
    std::string m_resourcesPath;
    void showErrorMessage(const std::string &message) const;
    void onPushButtonOK();
    void onRewardTypeChanged();
    void onPushButtonBrowseInventoryItem();
};

#endif  // MAPEDITOR_SRC_EDITTILEACTIONOPENCHESTPROPERTIESFORM_HPP_
