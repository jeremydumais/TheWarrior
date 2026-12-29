#include "editTileActionOpenChestPropertiesForm.hpp"
#include <fmt/format.h>
#include <QFileDialog>
#include <QImageReader>
#include <QMessageBox>
#include <algorithm>
#include <string>
#include "errorMessage.hpp"
#include "gameData.hpp"
#include "inventoryItemPickerForm.hpp"
#include "itemType.hpp"
#include "openChestActionPropertiesConverter.hpp"
#include "uiUtils.hpp"

using commoneditor::ui::ErrorMessage;
using commoneditor::ui::UIUtils;
using thewarrior::models::ChestContentType;
using thewarrior::models::GameData;
using thewarrior::models::ItemType;
using thewarrior::models::OpenChestActionProperties;
using thewarrior::models::OpenChestActionPropertiesConverter;

EditTileActionOpenChestPropertiesForm::EditTileActionOpenChestPropertiesForm(QWidget *parent,
        const std::map<std::string, std::string> &properties,
        const std::shared_ptr<GameData> &gameData,
        const std::string &resourcesPath)
  : QDialog(parent),
  ui(Ui::editTileActionOpenChestPropertiesFormClass()),
  m_properties(properties),
  m_gameData(gameData),
  m_resourcesPath(resourcesPath) {
    ui.setupUi(this);
    setWindowIcon(QIcon(":/MapEditor Icon.png"));
    connect(ui.pushButtonOK, &QPushButton::clicked, this, &EditTileActionOpenChestPropertiesForm::onPushButtonOK);
    connect(ui.pushButtonCancel, &QPushButton::clicked, this, &EditTileActionOpenChestPropertiesForm::reject);
    connect(ui.radioButtonItem, &QRadioButton::toggled, this, &EditTileActionOpenChestPropertiesForm::onRewardTypeChanged);
    connect(ui.radioButtonGold, &QRadioButton::toggled, this, &EditTileActionOpenChestPropertiesForm::onRewardTypeChanged);
    connect(ui.radioButtonNothing, &QRadioButton::toggled, this, &EditTileActionOpenChestPropertiesForm::onRewardTypeChanged);
    connect(ui.pushButtonBrowseInventoryItem, &QPushButton::clicked, this, &EditTileActionOpenChestPropertiesForm::onPushButtonBrowseInventoryItem);

    auto props = OpenChestActionPropertiesConverter::fromMap(m_properties);
    ui.spinBoxObjectTextureIndexOpenedChest->setValue(props.getOpenedTextureIndex());
    if (props.getContentType() == ChestContentType::Item) {
        ui.radioButtonItem->setChecked(true);
        ui.lineEditItemIdInside->setText(props.getItemId().c_str());
    } else if (props.getContentType() == ChestContentType::Gold) {
        ui.radioButtonGold->setChecked(true);
        ui.spinBoxGoldAmount->setValue(static_cast<int>(props.getGoldAmount()));
    } else {
        ui.radioButtonNothing->setChecked(true);
    }
}

const std::map<std::string, std::string> &EditTileActionOpenChestPropertiesForm::getUpdatedProperties() const {
    return m_properties;
}

void EditTileActionOpenChestPropertiesForm::onPushButtonOK() {
    int openedTextureIndex = ui.spinBoxObjectTextureIndexOpenedChest->value();
    if (openedTextureIndex <= -1) {
        ErrorMessage::show("The Object Texture Index for opened chest must have a positive value.");
        return;
    }

    m_properties.clear();
    OpenChestActionProperties props;
    props.setOpenedTextureIndex(openedTextureIndex);

    if (ui.radioButtonItem->isChecked()) {
        props.setContentType(ChestContentType::Item);
        props.setItemId(ui.lineEditItemIdInside->text().toStdString());
    } else if (ui.radioButtonGold->isChecked()) {
        props.setContentType(ChestContentType::Gold);
        props.setGoldAmount(static_cast<unsigned int>(ui.spinBoxGoldAmount->value()));
    } else {
        props.setContentType(ChestContentType::Nothing);
    }
    m_properties = OpenChestActionPropertiesConverter::toMap(props);

    accept();
}

void EditTileActionOpenChestPropertiesForm::onPushButtonBrowseInventoryItem() {
    InventoryItemPickerForm formInventoryItemPicker(this,
        m_gameData,
        m_resourcesPath,
        {ItemType::Weapon, ItemType::Armor, ItemType::StatsItem, ItemType::Item});
    UIUtils::centerToScreen(&formInventoryItemPicker);
    if (formInventoryItemPicker.exec() == QDialog::Accepted) {
        const auto itemId = formInventoryItemPicker.getResult();
        ui.lineEditItemIdInside->setText(itemId.c_str());
    }
}

void EditTileActionOpenChestPropertiesForm::onRewardTypeChanged() {
    ui.pageItem->setVisible(ui.radioButtonItem->isChecked());
    ui.pageGold->setVisible(ui.radioButtonGold->isChecked());
}
