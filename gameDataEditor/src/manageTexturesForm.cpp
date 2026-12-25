#include "manageTexturesForm.hpp"
#include <QMessageBox>
#include <QIcon>
#include <fmt/format.h>
#include <memory>
#include <utility>
#include "editTextureForm.hpp"
#include "errorMessage.hpp"
#include "manageTexturesController.hpp"
#include "textureDTO.hpp"

using commoneditor::ui::ErrorMessage;
using commoneditor::ui::ManageTextureController;
using commoneditor::ui::TextureDTO;
using thewarrior::models::ItemStore;

ManageTexturesForm::ManageTexturesForm(QWidget *parent,
        const std::string &resourcesPath,
        ItemStore &itemStore)
    : QDialog(parent),
    ui(Ui::manageTexturesFormClass()),
    m_resourcesPath(resourcesPath),
    m_controller(itemStore) {
    ui.setupUi(this);
    setWindowIcon(QIcon(":/GameDataEditor Icon.png"));
    connectUIActions();
    refreshTextureList();
}

void ManageTexturesForm::connectUIActions() {
    connect(ui.pushButtonClose, &QPushButton::clicked, this, &ManageTexturesForm::onPushButtonCloseClick);
    connect(ui.pushButtonAddTexture, &QPushButton::clicked, this, &ManageTexturesForm::onPushButtonAddClick);
    connect(ui.pushButtonEditTexture, &QPushButton::clicked, this, &ManageTexturesForm::onPushButtonEditClick);
    connect(ui.pushButtonDeleteTexture, &QPushButton::clicked, this, &ManageTexturesForm::onPushButtonDeleteClick);
    connect(ui.tableWidgetTextures, &QTableWidget::itemDoubleClicked, this, &ManageTexturesForm::onTableWidgetTexturesDoubleClicked);
    tableWidgetTexturesKeyWatcher.installOn(ui.tableWidgetTextures);
    connect(&tableWidgetTexturesKeyWatcher, &QTableWidgetKeyPressWatcher::keyPressed, this, &ManageTexturesForm::onTableWidgetTexturesKeyPressEvent);
}
    
bool ManageTexturesForm::isDirty() const {
    return m_controller.isDirty();
}

void ManageTexturesForm::refreshTextureList() {
    ui.tableWidgetTextures->model()->removeRows(0, ui.tableWidgetTextures->rowCount());
    int index {0};
    for (const auto &textureName : m_controller.getTexturesNames()) {
        ui.tableWidgetTextures->insertRow(index);
        ui.tableWidgetTextures->setItem(index, 0, new QTableWidgetItem(textureName.c_str()));
        index++;
    }
}

void ManageTexturesForm::onPushButtonCloseClick() {
    close();
}

std::unique_ptr<TextureDTO> ManageTexturesForm::getSelectedTextureInTextureList() {
    auto selectedRows = ui.tableWidgetTextures->selectionModel()->selectedRows();
    if (selectedRows.count() == 1) {
        // Find the selected texture
        auto selectedItemName { selectedRows[0].data().toString().toStdString() };
        return m_controller.getTextureByName(selectedItemName);
    }
    return nullptr;
}

void ManageTexturesForm::onPushButtonAddClick() {
    auto allTextureNames = m_controller.getTexturesNames();
    EditTextureForm editTextureForm(this,
            m_resourcesPath,
            nullptr,
            allTextureNames);
    if (editTextureForm.exec() == QDialog::Accepted) {
        if (!m_controller.addTexture(editTextureForm.getTextureInfo())) {
            ErrorMessage::show("Unable to add the texture.");
        } else {
            m_controller.setDirty();
        }
        refreshTextureList();
    }
}

void ManageTexturesForm::onPushButtonEditClick() {
    auto selectedTexture = getSelectedTextureInTextureList();
    if (selectedTexture != nullptr) {
        auto allTextureNames = m_controller.getTexturesNames();
        auto originalName = selectedTexture->name;
        bool textureAlreadyUsed = m_controller.isTextureAlreadyUsed(originalName);
        EditTextureForm formEditTexture(this, 
            m_resourcesPath, 
            std::move(selectedTexture), 
            allTextureNames, 
            textureAlreadyUsed);
        if (formEditTexture.exec() == QDialog::Accepted) {
            auto updatedTextureInfo = formEditTexture.getTextureInfo();
            if (textureAlreadyUsed && originalName != updatedTextureInfo->name) {
                ErrorMessage::show("The name of the texture cannot be changed as it is already used.");
                return;
            }
            if (!m_controller.replaceTexture(originalName, std::move(updatedTextureInfo))) {
                ErrorMessage::show("Unable to replace the texture.");
            } else {
                m_controller.setDirty();
            }
            refreshTextureList();
        }
    }
}

void ManageTexturesForm::onPushButtonDeleteClick() {
    auto selectedTexture = getSelectedTextureInTextureList();
    if (selectedTexture != nullptr) {
        QMessageBox msgBox;
        msgBox.setText(fmt::format("Are you sure you want to delete the texture {0}?", selectedTexture->name).c_str());
        msgBox.setWindowTitle("Confirmation");
        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Cancel);
        if (msgBox.exec() == QMessageBox::Yes) {
            if (!m_controller.removeTexture(selectedTexture->name)) {
                ErrorMessage::show(m_controller.getLastError());
            } else {
                m_controller.setDirty();
            }
            refreshTextureList();
        }
    }
}

void ManageTexturesForm::onTableWidgetTexturesDoubleClicked(QTableWidgetItem *item) {
    if (item != nullptr) {
        onPushButtonEditClick();
    }
}

void ManageTexturesForm::onTableWidgetTexturesKeyPressEvent(int key, int, int) {
    if (key == Qt::Key_Delete) {
        onPushButtonDeleteClick();
    }
}
