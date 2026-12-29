#include <fmt/format.h>
#include <qcombobox.h>
#include <qnamespace.h>
#include <qtablewidget.h>
#include <algorithm>
#include <set>
#include <string>
#include <vector>
#include "glComponentController.hpp"
#include "mapTileDTO.hpp"
#include "mapTileTriggerDTO.hpp"
#include "tilePropsComponent.hpp"
#include "editMapTileTriggerForm.hpp"
#include "errorMessage.hpp"
#include "uiUtils.hpp"

using commoneditor::ui::ErrorMessage;
using commoneditor::ui::UIUtils;
using mapeditor::controllers::GLComponentController;
using mapeditor::controllers::MapTileDTO;
using mapeditor::controllers::MapTileTriggerDTO;

void setEnabledWidgetsInLayout(QLayout *layout, bool enabled);
bool isChildWidgetOfAnyLayout(QLayout *layout, QWidget *widget);

TilePropsComponent::TilePropsComponent(QWidget *parent,
        MainForm_GLComponent *glComponent,
        GLComponentController *glComponentController)
    : QWidget(parent),
      ui(Ui::TilePropsComponent()),
      m_controller(glComponentController),
      m_glComponent(glComponent),
      m_disableFieldsChangedEvent(false) {
      ui.setupUi(this);
      connectUIActions();
      onTileUnselected();
}

void TilePropsComponent::connectUIActions() {
    connect(m_glComponent,
            &MainForm_GLComponent::tileSelected,
            this,
            &TilePropsComponent::onTileSelected);
    connect(m_glComponent,
            &MainForm_GLComponent::tileUnselected,
            this,
            &TilePropsComponent::onTileUnselected);
    connect(m_glComponent,
            &MainForm_GLComponent::tileTriggerChanged,
            this,
            &TilePropsComponent::onTileTriggerChanged);
    connect(m_glComponent,
            &MainForm_GLComponent::tilePropsChanged,
            this,
            &TilePropsComponent::onTilePropsChanged);
    connect(ui.lineEditTexName,
            &QLineEdit::editingFinished,
            this,
            &TilePropsComponent::onLineEditTexNameEditingFinished);
    connect(ui.spinBoxTexIndex,
            static_cast<void(QAbstractSpinBox::*)()>(&QSpinBox::editingFinished),
            this,
            &TilePropsComponent::onSpinBoxTexIndexEditingFinished);
    connect(ui.lineEditObjTexName,
            &QLineEdit::editingFinished,
            this,
            &TilePropsComponent::onLineEditObjTexNameEditingFinished);
    connect(ui.spinBoxObjTexIndex,
            static_cast<void(QAbstractSpinBox::*)()>(&QSpinBox::editingFinished),
            this,
            &TilePropsComponent::onSpinBoxObjTexIndexEditingFinished);
    connect(ui.checkBoxTileCanSteppedOn,
            &QCheckBox::stateChanged,
            this,
            &TilePropsComponent::onCheckBoxTileCanSteppedOnChanged);
    connect(ui.checkBoxAllowsInteractionThrough,
            &QCheckBox::stateChanged,
            this,
            &TilePropsComponent::onCheckBoxAllowsInteractionThroughChanged);
    connect(ui.checkBoxObjectAbovePlayer,
            &QCheckBox::stateChanged,
            this,
            &TilePropsComponent::onCheckBoxObjectAbovePlayerChanged);
    connect(ui.checkBoxIsWallToClimb,
            &QCheckBox::stateChanged,
            this,
            &TilePropsComponent::onCheckBoxIsWallToClimbChanged);
    connect(ui.comboBoxMonsterZoneApplied,
            static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
            this,
            &TilePropsComponent::onComboBoxMonsterZoneCurrentIndexChanged);
    connect(ui.pushButtonClearMonsterZone,
            &QPushButton::clicked,
            this,
            &TilePropsComponent::onPushButtonClearMonsterZoneClick);
    connect(ui.pushButtonAddTileEvent,
            &QPushButton::clicked,
            this,
            &TilePropsComponent::onPushButtonAddTileEventClick);
    connect(ui.pushButtonEditTileEvent,
            &QPushButton::clicked,
            this,
            &TilePropsComponent::onPushButtonEditTileEventClick);
    connect(ui.pushButtonDeleteTileEvent,
            &QPushButton::clicked,
            this,
            &TilePropsComponent::onPushButtonDeleteTileEventClick);
    connect(ui.tableWidgetMapTileTriggers,
            &QTableWidget::itemDoubleClicked,
            this,
            &TilePropsComponent::onPushButtonEditTileEventClick);
    tableWidgetMapTileTriggersKeyWatcher.installOn(ui.tableWidgetMapTileTriggers);
    connect(&tableWidgetMapTileTriggersKeyWatcher,
            &QTableWidgetKeyPressWatcher::keyPressed,
            this,
            &TilePropsComponent::onTableWidgetMapTileTriggersKeyPressEvent);
}

void TilePropsComponent::reset() {
    ui.labelTileCoordXY->clear();
    ui.lineEditTexName->clear();
    ui.spinBoxTexIndex->clear();
    ui.lineEditObjTexName->clear();
    ui.spinBoxObjTexIndex->clear();
    ui.checkBoxTileCanSteppedOn->setChecked(false);
    ui.checkBoxAllowsInteractionThrough->setChecked(false);
    ui.checkBoxObjectAbovePlayer->setChecked(false);
    ui.checkBoxIsWallToClimb->setChecked(false);
    ui.comboBoxMonsterZoneApplied->setCurrentIndex(-1);
    refreshEventList({});
}

void TilePropsComponent::refresh() {
    onTileSelected(m_controller.getSelectedTiles());
}

void TilePropsComponent::refreshMonsterZones(const std::vector<mapeditor::controllers::MonsterZoneDTO> &zones) {
int selectedComboBoxIndex = ui.comboBoxMonsterZoneApplied->currentIndex();
    ui.comboBoxMonsterZoneApplied->model()->removeRows(0, ui.comboBoxMonsterZoneApplied->count());
    int i = 0;
    for (const auto &zone : zones) {
        ui.comboBoxMonsterZoneApplied->insertItem(i, zone.m_name.c_str());
        i++;
    }
    if (selectedComboBoxIndex == -1 || m_controller.getSelectedTiles().size() == 0) {
        ui.comboBoxMonsterZoneApplied->setCurrentIndex(-1);
    } else if (selectedComboBoxIndex < ui.comboBoxMonsterZoneApplied->count()) {
        ui.comboBoxMonsterZoneApplied->setCurrentIndex(selectedComboBoxIndex);
    }
}

void TilePropsComponent::refreshMonsterZoneComboBoxEnableStatus() {
    auto selectedMapTiles = m_controller.getSelectedTiles();
    if (selectedMapTiles.size() == 0) {
        return;
    }
    bool isUseOnlyOneMonsterZone = m_glComponent->isUseOnlyOneMonsterZone();
    ui.comboBoxMonsterZoneApplied->setEnabled(!isUseOnlyOneMonsterZone);
    ui.pushButtonClearMonsterZone->setEnabled(!isUseOnlyOneMonsterZone);
    if (isUseOnlyOneMonsterZone) {
        ui.comboBoxMonsterZoneApplied->setToolTip("This field is disabled because the unique monster zone is apply to all the map.");
    } else {
        ui.comboBoxMonsterZoneApplied->setToolTip("");
    }
}

void TilePropsComponent::setOnlyOneMonsterZoneForMap(bool) {
    refreshMonsterZoneComboBoxEnableStatus();
}

void TilePropsComponent::disableFieldsChangeEvent() {
    m_disableFieldsChangedEvent = true;
}

void TilePropsComponent::enableFieldsChangeEvent() {
    m_disableFieldsChangedEvent = false;
}
    
void TilePropsComponent::refreshGameDataAvailability() {
    const bool isGameDataAvailable = m_controller.getGLComponentController()->getGameData() != nullptr;
    ui.tableWidgetMapTileTriggers->setEnabled(isGameDataAvailable);
    ui.pushButtonAddTileEvent->setEnabled(isGameDataAvailable);
    ui.pushButtonEditTileEvent->setEnabled(isGameDataAvailable);
    ui.pushButtonDeleteTileEvent->setEnabled(isGameDataAvailable);
}

void TilePropsComponent::refreshEventList(const std::set<mapeditor::controllers::MapTileTriggerDTO> &triggers) {
    ui.tableWidgetMapTileTriggers->model()->removeRows(0, ui.tableWidgetMapTileTriggers->rowCount());
    if (triggers.size() > 0) {
        int indexTrigger {0};
        for (const auto &trigger : triggers) {
            ui.tableWidgetMapTileTriggers->insertRow(indexTrigger);
            ui.tableWidgetMapTileTriggers->setItem(indexTrigger, 0,
                    new QTableWidgetItem(trigger.event.c_str()));
            indexTrigger++;
        }
    }
}

template <typename T, typename Getter, typename Setter>
void updateUIField(const std::vector<MapTileDTO> &tiles,
        T *uiField,
        const Getter& getter,
        const Setter& setter) {
    if (std::all_of(tiles.begin(), tiles.end(), [&](const MapTileDTO &tile) {
        return getter(tile) == getter(tiles.at(0));
    })) {
        setter(uiField, getter(tiles.at(0)), false);
    } else {
        setter(uiField, {}, true);
    }
}
void TilePropsComponent::onTileSelected(std::vector<MapTileDTO> tiles) {
    if (tiles.empty()) {
        onTileUnselected();
        return;
    }
    auto coord = m_controller.getCoordFromSingleSelectedTile();
    if (!coord.has_value()) {
        ui.labelTileCoordXY->setText("X: <multi>, Y: <multi>");
    } else {
        ui.labelTileCoordXY->setText(fmt::format("X: {0}, Y: {1}", coord->x(), coord->y()).c_str());
    }

    m_disableFieldsChangedEvent = true;

    updateUIField(tiles, ui.lineEditTexName, [](const MapTileDTO &tile) { return tile.textureName; },
    [](QLineEdit *field, const std::string& value, bool) { field->setText(value.c_str()); });

    updateUIField(tiles, ui.spinBoxTexIndex, [](const MapTileDTO &tile) { return tile.textureIndex; },
    [](QSpinBox *field, int value, bool empty) { empty ? field->clear() : field->setValue(value); });

    updateUIField(tiles, ui.lineEditObjTexName, [](const MapTileDTO &tile) { return tile.objectTextureName; },
    [](QLineEdit *field, const std::string& value, bool) { field->setText(value.c_str()); });

    updateUIField(tiles, ui.spinBoxObjTexIndex, [](const MapTileDTO &tile) { return tile.objectTextureIndex; },
    [](QSpinBox *field, int value, bool empty) { empty ? field->clear() : field->setValue(value); });

    updateUIField(tiles, ui.checkBoxObjectAbovePlayer, [](const MapTileDTO &tile) { return tile.objectAbovePlayer; },
    [](QCheckBox *field, bool value, bool empty) { empty ? field->setChecked(false) : field->setChecked(value); });

    updateUIField(tiles, ui.checkBoxTileCanSteppedOn, [](const MapTileDTO &tile) { return tile.canSteppedOn; },
    [](QCheckBox *field, bool value, bool empty) { empty ? field->setChecked(false) : field->setChecked(value); });

    updateUIField(tiles, ui.checkBoxAllowsInteractionThrough, [](const MapTileDTO &tile) { return tile.allowsInteractionThrough; },
    [](QCheckBox *field, bool value, bool empty) { empty ? field->setChecked(false) : field->setChecked(value); });

    updateUIField(tiles, ui.checkBoxIsWallToClimb, [](const MapTileDTO &tile) { return tile.isWallToClimb; },
    [](QCheckBox *field, bool value, bool empty) { empty ? field->setChecked(false) : field->setChecked(value); });

    updateUIField(tiles, ui.comboBoxMonsterZoneApplied, [](const MapTileDTO &tile) { return tile.monsterZoneIndex; },
    [](QComboBox *field, int value, bool empty) { empty ? field->setCurrentIndex(-1) : field->setCurrentIndex(value); });

    refreshEventList(m_controller.getTilesCommonTriggers());
    m_disableFieldsChangedEvent = false;
    setEnabledWidgetsInLayout(ui.verticalLayout_4, true);
    refreshGameDataAvailability();
    refreshMonsterZoneComboBoxEnableStatus();
}

void TilePropsComponent::onTileUnselected() {
    ui.labelTileCoordXY->clear();
    ui.lineEditTexName->clear();
    ui.spinBoxTexIndex->clear();
    ui.lineEditObjTexName->clear();
    ui.spinBoxObjTexIndex->clear();
    ui.checkBoxTileCanSteppedOn->setChecked(false);
    ui.checkBoxAllowsInteractionThrough->setChecked(false);
    ui.checkBoxObjectAbovePlayer->setChecked(false);
    ui.checkBoxIsWallToClimb->setChecked(false);
    ui.comboBoxMonsterZoneApplied->setCurrentIndex(-1);
    refreshEventList({});
    setEnabledWidgetsInLayout(ui.verticalLayout_4, false);
}

void TilePropsComponent::onTilePropsChanged() {
    onTileSelected(m_controller.getSelectedTiles());
}

void TilePropsComponent::onTileTriggerChanged() {
    refreshEventList(m_controller.getTilesCommonTriggers());
}

void setEnabledWidgetsInLayout(QLayout *layout, bool enabled) {
    if (layout == nullptr) {
        return;
    }

    QWidget *pw = layout->parentWidget();
    if (pw == nullptr) {
        return;
    }

    foreach(QWidget *w, pw->findChildren<QWidget*>()) {
        if (isChildWidgetOfAnyLayout(layout, w)) {
            w->setEnabled(enabled);
        }
    }
}

bool isChildWidgetOfAnyLayout(QLayout *layout, QWidget *widget) {
    if (layout == nullptr || widget == nullptr) {
        return false;
    }

    if (layout->indexOf(widget) >= 0) {
        return true;
    }

    foreach(QObject *o, layout->children()) {
        if (isChildWidgetOfAnyLayout(qobject_cast<QLayout *>(o), widget)) {
            return true;
        }
    }
    return false;
}

void TilePropsComponent::onLineEditTexNameEditingFinished() {
    if (!m_disableFieldsChangedEvent) {
        auto tiles = m_controller.getSelectedTiles();
        if (!std::all_of(tiles.begin(), tiles.end(), [&](const MapTileDTO &tile) {
            return ui.lineEditTexName->text().toStdString() == tile.textureName;
        })) {
            m_glComponent->pushCurrentStateToHistory();
            m_controller.setTilesTextureName(ui.lineEditTexName->text().toStdString());
        }
        m_glComponent->updateGL();
    }
}

void TilePropsComponent::onSpinBoxTexIndexEditingFinished() {
    if (!m_disableFieldsChangedEvent) {
        auto tiles = m_controller.getSelectedTiles();
        if (!std::all_of(tiles.begin(), tiles.end(), [&](const MapTileDTO &tile) {
            return ui.spinBoxTexIndex->value() == tile.textureIndex;
        })) {
            m_glComponent->pushCurrentStateToHistory();
            m_controller.setTilesTextureIndex(ui.spinBoxTexIndex->value());
        }
        m_glComponent->updateGL();
    }
}

void TilePropsComponent::onLineEditObjTexNameEditingFinished() {
    if (!m_disableFieldsChangedEvent) {
        auto tiles = m_controller.getSelectedTiles();
        if (!std::all_of(tiles.begin(), tiles.end(), [&](const MapTileDTO &tile) {
            return ui.lineEditObjTexName->text().toStdString() == tile.objectTextureName;
        })) {
            m_glComponent->pushCurrentStateToHistory();
            m_controller.setTilesObjectTextureName(ui.lineEditObjTexName->text().toStdString());
        }
        m_glComponent->updateGL();
    }
}

void TilePropsComponent::onSpinBoxObjTexIndexEditingFinished() {
    if (!m_disableFieldsChangedEvent) {
        auto tiles = m_controller.getSelectedTiles();
        if (!std::all_of(tiles.begin(), tiles.end(), [&](const MapTileDTO &tile) {
            return ui.spinBoxObjTexIndex->value() == tile.objectTextureIndex;
        })) {
            m_glComponent->pushCurrentStateToHistory();
            m_controller.setTilesObjectTextureIndex(ui.spinBoxObjTexIndex->value());
        }
        m_glComponent->updateGL();
    }
}

void TilePropsComponent::onCheckBoxObjectAbovePlayerChanged(int state) {
    if (!m_disableFieldsChangedEvent) {
        m_glComponent->pushCurrentStateToHistory();
        m_controller.setTilesObjectAbovePlayer(state == Qt::Checked);
        m_glComponent->updateGL();
    }
}

void TilePropsComponent::onCheckBoxTileCanSteppedOnChanged(int state) {
    if (!m_disableFieldsChangedEvent) {
        // Check if NPCs occupy some of the selected tiles
        if (state == Qt::Unchecked && !m_controller.canDisableCanSteppedOnForSelectedTiles()) {
            m_disableFieldsChangedEvent = true;
            ui.checkBoxTileCanSteppedOn->setCheckState(Qt::Checked);
            m_disableFieldsChangedEvent = false;
            ErrorMessage::show("Cannot disable the 'Can player step on' option for the selected tiles because one or more NPCs are assigned to them.");
            return;
        }
        m_glComponent->pushCurrentStateToHistory();
        m_controller.setTilesCanSteppedOn(state == Qt::Checked);
        m_glComponent->updateGL();
    }
}

void TilePropsComponent::onCheckBoxAllowsInteractionThroughChanged(int state) {
    if (!m_disableFieldsChangedEvent) {
        m_glComponent->pushCurrentStateToHistory();
        m_controller.setTilesAllowsInteractionThrough(state == Qt::Checked);
        m_glComponent->updateGL();
    }
}

void TilePropsComponent::onCheckBoxIsWallToClimbChanged(int state) {
    if (!m_disableFieldsChangedEvent) {
        m_glComponent->pushCurrentStateToHistory();
        m_controller.setTilesIsWallToClimb(state == Qt::Checked);
        m_glComponent->updateGL();
    }
}

void TilePropsComponent::onComboBoxMonsterZoneCurrentIndexChanged(int index) {
    if (!m_disableFieldsChangedEvent) {
        auto tiles = m_controller.getSelectedTiles();
        if (!std::all_of(tiles.begin(), tiles.end(), [&](const MapTileDTO &tile) {
            return index == tile.monsterZoneIndex;
        })) {
            m_glComponent->pushCurrentStateToHistory();
            m_controller.setTilesMonsterZoneIndex(index);
        }
        m_glComponent->updateGL();
    }
}

boost::optional<MapTileTriggerDTO> TilePropsComponent::getSelectedTrigger() {
    if (ui.tableWidgetMapTileTriggers->selectionModel()->hasSelection()) {
        // Find the selected trigger
        auto selectedItemName = ui.tableWidgetMapTileTriggers->selectionModel()->selectedRows()[0].data().toString().toStdString();
        return m_controller.findMapTileTriggerByEvent(selectedItemName);
    }
    return {};
}

void TilePropsComponent::onPushButtonClearMonsterZoneClick() {
    if (!m_disableFieldsChangedEvent) {
        m_glComponent->pushCurrentStateToHistory();
        m_controller.setTilesMonsterZoneIndex(-1);
        ui.comboBoxMonsterZoneApplied->setCurrentIndex(-1);
        m_glComponent->updateGL();
    }
}

void TilePropsComponent::onPushButtonAddTileEventClick() {
    m_glComponent->stopAutoUpdate();
    auto selectedMapTiles = m_controller.getSelectedTiles();
    if (!selectedMapTiles.empty()) {
        // Create a flat list of all tiles triggers
        std::vector<MapTileTriggerDTO> combinedTriggers = {};
        for (const auto &tile : selectedMapTiles) {
            combinedTriggers.insert(combinedTriggers.end(),
                    tile.triggers.begin(),
                    tile.triggers.end());
        }
        EditMapTileTriggerForm formEditMapTileTrigger(this,
                m_glComponent->getControllerPtr(),
                m_glComponent->getResourcesPath(),
                {},
                combinedTriggers);
        UIUtils::centerToScreen(&formEditMapTileTrigger);
        if (formEditMapTileTrigger.exec() == QDialog::Accepted) {
            m_glComponent->pushCurrentStateToHistory();
            m_controller.addTilesTrigger(formEditMapTileTrigger.getUpdatedTrigger());
            refreshEventList(m_controller.getTilesCommonTriggers());
        }
    }
    m_glComponent->startAutoUpdate();
}

void TilePropsComponent::onPushButtonEditTileEventClick() {
    m_glComponent->stopAutoUpdate();
    auto selectedMapTiles = m_controller.getSelectedTiles();
    if (!selectedMapTiles.empty()) {
        // Create a flat list of all tiles triggers
        std::vector<MapTileTriggerDTO> combinedTriggers = {};
        for (const auto &tile : selectedMapTiles) {
            combinedTriggers.insert(combinedTriggers.end(),
                    tile.triggers.begin(),
                    tile.triggers.end());
        }
        //// Find the selected event
        auto selectedMapTileTrigger { getSelectedTrigger() };
        if (selectedMapTileTrigger.has_value()) {
            EditMapTileTriggerForm formEditMapTileTrigger(this,
                    m_controller.getGLComponentController(),
                    m_glComponent->getResourcesPath(),
                    selectedMapTileTrigger,
                    combinedTriggers);
            UIUtils::centerToScreen(&formEditMapTileTrigger);
            if (formEditMapTileTrigger.exec() == QDialog::Accepted) {
                m_glComponent->pushCurrentStateToHistory();
                if (!m_controller.updateTilesTrigger(selectedMapTileTrigger.value(),
                        formEditMapTileTrigger.getUpdatedTrigger())) {
                    ErrorMessage::show("An error occurred while trying to update the selected trigger.\n"
                            "Some selected tiles may have been updated.");
                }
                refreshEventList(m_controller.getTilesCommonTriggers());
            }
        }
    }
    m_glComponent->startAutoUpdate();
}

void TilePropsComponent::onPushButtonDeleteTileEventClick() {
    m_glComponent->stopAutoUpdate();
    auto selectedMapTiles = m_controller.getSelectedTiles();
    if (!selectedMapTiles.empty()) {
        // Create a flat list of all tiles triggers
        std::vector<MapTileTriggerDTO> combinedTriggers = {};
        for (const auto &tile : selectedMapTiles) {
            combinedTriggers.insert(combinedTriggers.end(),
                    tile.triggers.begin(),
                    tile.triggers.end());
        }
        //// Find the selected event
        auto selectedMapTileTrigger { getSelectedTrigger() };
        if (selectedMapTileTrigger.has_value()) {
            QMessageBox msgBox;
            msgBox.setText(fmt::format("Are you sure you want to delete the trigger {0}?",
                        selectedMapTileTrigger->event).c_str());
            msgBox.setWindowTitle("Confirmation");
            msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
            msgBox.setDefaultButton(QMessageBox::Cancel);
            if (msgBox.exec() == QMessageBox::Yes) {
                m_glComponent->pushCurrentStateToHistory();
                if (!m_controller.deleteTilesTrigger(selectedMapTileTrigger.value())) {
                    ErrorMessage::show("An error occurred while trying to delete the selected trigger.\n"
                            "Some selected tiles may have been updated.");
                }
                refreshEventList(m_controller.getTilesCommonTriggers());
            }
        }
    }
    m_glComponent->startAutoUpdate();
}

void TilePropsComponent::onTableWidgetMapTileTriggersKeyPressEvent(int key, int, int) {
    if (key == Qt::Key_Delete) {
        onPushButtonDeleteTileEventClick();
    }
}

