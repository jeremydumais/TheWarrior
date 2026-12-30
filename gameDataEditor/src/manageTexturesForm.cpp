#include <QMessageBox>
#include <QIcon>
#include <QDir>
#include "texturePreview.hpp"
#include <fmt/format.h>
#include <memory>
#include <utility>
#include "editTextureForm.hpp"
#include "errorMessage.hpp"
#include "iTextureStore.hpp"
#include "manageTexturesController.hpp"
#include "manageTexturesForm.hpp"
#include "textureDTO.hpp"

using commoneditor::ui::ErrorMessage;
using commoneditor::ui::ManageTextureController;
using commoneditor::ui::TextureDTO;
using thewarrior::models::ITextureStore;

ManageTexturesForm::ManageTexturesForm(QWidget *parent,
        const std::string &resourcesPath,
        const std::shared_ptr<ITextureStore> &textureStore)
    : QDialog(parent),
    ui(Ui::manageTexturesFormClass()),
    m_resourcesPath(resourcesPath),
    m_controller(textureStore) {
    ui.setupUi(this);
    setWindowIcon(QIcon(":/GameDataEditor Icon.png"));
    auto *table = ui.tableWidgetTextures;
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setShowGrid(false);
    table->setIconSize(QSize(44, 44));
    table->verticalHeader()->setDefaultSectionSize(58);
    auto *header = table->horizontalHeader();
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setSectionResizeMode(0, QHeaderView::Stretch);
    header->setSectionResizeMode(1, QHeaderView::Stretch);
    header->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    header->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    connectUIActions();
    refreshTextureList();
}

void ManageTexturesForm::connectUIActions() {
    connect(ui.searchTextures, &QLineEdit::textChanged, this, &ManageTexturesForm::filterTextures);
    connect(ui.tableWidgetTextures, &QTableWidget::itemSelectionChanged,
            this, &ManageTexturesForm::updateSelectionActions);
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
    auto *table = ui.tableWidgetTextures;
    const auto selected = table->selectionModel()->selectedRows();
    const auto previous = selected.isEmpty() ? QString() : selected.first().data().toString();
    table->setRowCount(0);
    const QDir textures(QString::fromStdString(m_resourcesPath) + "/textures");
    for (const auto &name : m_controller.getTexturesNames()) {
        const auto texture = m_controller.getTextureByName(name);
        if (!texture) {
            continue;
        }
        const int row = table->rowCount();
        table->insertRow(row);
        auto *item = new QTableWidgetItem(QString::fromStdString(name));
        const auto filename = QString::fromStdString(texture->filename);
        const QImage image(textures.filePath(filename));
        if (!image.isNull()) {
            const auto tile = gamedataeditor::firstVisibleTile(image, texture->tileWidth, texture->tileHeight);
            const auto thumbnail = image.copy(tile).scaled(table->iconSize(), Qt::KeepAspectRatio);
            item->setIcon(QIcon(QPixmap::fromImage(thumbnail)));
        }
        table->setItem(row, 0, item);
        table->setItem(row, 1, new QTableWidgetItem(filename));
        table->setItem(row, 2, new QTableWidgetItem(tr("%1 × %2").arg(texture->width).arg(texture->height)));
        table->setItem(row, 3, new QTableWidgetItem(tr("%1 × %2").arg(texture->tileWidth).arg(texture->tileHeight)));
        if (previous == item->text()) {
            table->selectRow(row);
        }
    }
    filterTextures();
}

void ManageTexturesForm::filterTextures() {
    auto *table = ui.tableWidgetTextures;
    const auto query = ui.searchTextures->text().trimmed();
    int count = 0;
    for (int row = 0; row < table->rowCount(); ++row) {
        const bool visible = table->item(row, 0)->text().contains(query, Qt::CaseInsensitive)
                          || table->item(row, 1)->text().contains(query, Qt::CaseInsensitive);
        if (!visible && table->item(row, 0)->isSelected()) {
            table->clearSelection();
        }
        table->setRowHidden(row, !visible);
        if (visible) {
            ++count;
        }
    }
    ui.textureCount->setText(tr("%1 of %2 textures").arg(count).arg(table->rowCount()));
    updateSelectionActions();
}

void ManageTexturesForm::updateSelectionActions() {
    const bool selected = ui.tableWidgetTextures->selectionModel()->hasSelection();
    ui.pushButtonEditTexture->setEnabled(selected);
    ui.pushButtonDeleteTexture->setEnabled(selected);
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
        QMessageBox msgBox(this);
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
