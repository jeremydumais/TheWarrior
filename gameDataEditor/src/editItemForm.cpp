#include "editItemForm.hpp"
#include "errorMessage.hpp"
#include "texturePickerForm.hpp"
#include <qtimer.h>

using namespace commoneditor::ui;
using namespace gamedataeditor::controllers;
using namespace thewarrior::models;

EditItemForm::EditItemForm(QWidget *parent,
        const std::string &resourcesPath,
        std::shared_ptr<ItemStore> itemStore,
        std::optional<std::string> itemIdToEdit)
    : EditItemFormBase(parent, resourcesPath, itemIdToEdit),
    ui(Ui::editItemFormClass()),
    m_controller(itemStore)
{
    ui.setupUi(this);
    setWindowIcon(QIcon(":/GameDataEditor Icon.png"));

    connectUIActions();
    if (m_itemIdToEdit.has_value()) {
        setWindowTitle(tr("Edit item"));
        ui.dialogTitle->setText(windowTitle());
        ui.pushButtonOK->setText(tr("&Apply changes"));
        if (!loadExistingItemToForm()) {
            QTimer::singleShot(0, this, SLOT(close()));
        }
    }
}

void EditItemForm::connectUIActions()
{
    connect(ui.pushButtonCancel, &QPushButton::clicked, this, &EditItemForm::onPushButtonCancelClick);
    connect(ui.pushButtonOK, &QPushButton::clicked, this, &EditItemForm::onPushButtonOKClick);
    connect(ui.pushButtonTexturePicker, &QPushButton::clicked, this, &EditItemForm::onPushButtonTexturePickerClick);
}

bool EditItemForm::loadExistingItemToForm()
{
    auto existingItem = m_controller.getItem(*m_itemIdToEdit);
    if (existingItem != nullptr) {
        ui.lineEditId->setText(existingItem->id.c_str());
        ui.lineEditName->setText(existingItem->name.c_str());
        ui.lineEditTextureName->setText(existingItem->textureName.c_str());
        ui.spinBoxTextureIndex->setValue(existingItem->textureIndex);
        ui.lineEditOptionalDescription->setText(existingItem->optionalDescription.c_str());
        ui.lineEditOptionalDescription->setCursorPosition(0);
        ui.spinBoxDefaultBuyPrice->setValue(static_cast<int>(existingItem->defaultBuyPrice));
        ui.spinBoxDefaultSellPrice->setValue(static_cast<int>(existingItem->defaultSellPrice));
    }
    else {
        ErrorMessage::show("Unable to load the selected item");
        return false;
    }
    return true;
}

void EditItemForm::onPushButtonCancelClick()
{
    reject();
}

void EditItemForm::onPushButtonOKClick()
{
    auto itemInfo = std::make_unique<ItemDTO>();
    itemInfo->id = ui.lineEditId->text().toStdString();
    itemInfo->name = ui.lineEditName->text().toStdString();
    itemInfo->textureName = ui.lineEditTextureName->text().toStdString();
    itemInfo->textureIndex = ui.spinBoxTextureIndex->value();
    itemInfo->optionalDescription = ui.lineEditOptionalDescription->text().toStdString();
    itemInfo->defaultBuyPrice = static_cast<unsigned int>(ui.spinBoxDefaultBuyPrice->value());
    itemInfo->defaultSellPrice = static_cast<unsigned int>(ui.spinBoxDefaultSellPrice->value());
    if (!m_itemIdToEdit.has_value()) {
        if (!m_controller.addItem(std::move(itemInfo))) {
            ErrorMessage::show(m_controller.getLastError());
            return;
        }
    }
    else {
        if (!m_controller.updateItem(std::move(itemInfo), *m_itemIdToEdit)) {
            ErrorMessage::show(m_controller.getLastError());
            return;
        }
    }
    accept();
}

void EditItemForm::onPushButtonTexturePickerClick()
{
    auto result = showTexturePicker({ ui.lineEditTextureName->text().toStdString(),
            ui.spinBoxTextureIndex->value() },
            m_controller.getTextureContainer());
    if (result.has_value()) {
        ui.lineEditTextureName->setText(result->textureName.c_str());
        ui.spinBoxTextureIndex->setValue(result->textureIndex);
    }
}
