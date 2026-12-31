#include <qtimer.h>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <boost/algorithm/string.hpp>
#include "editSpellForm.hpp"
#include "errorMessage.hpp"
#include "manageSpellController.hpp"
#include "spellStore.hpp"
#include "spellEffectType.hpp"
#include "spellUsageContext.hpp"
#include "textureContainer.hpp"
#include "texturePickerForm.hpp"
#include "textureSelectionInfo.hpp"

using commoneditor::ui::ErrorMessage;
using thewarrior::models::SpellStore; 
using thewarrior::models::SpellEffectType; 
using thewarrior::models::SpellUsageContext; 
using thewarrior::models::TextureContainer; 
using gamedataeditor::controllers::SpellDTO;

EditSpellForm::EditSpellForm(QWidget *parent,
                             const std::string &resourcesPath,
                             std::shared_ptr<SpellStore> spellStore,
                             std::optional<std::string> spellIdToEdit)
    : QDialog(parent),
      ui(Ui::editSpellFormClass()),
      m_controller(resourcesPath, std::move(spellStore), std::move(spellIdToEdit)) {
    ui.setupUi(this);
    setWindowIcon(QIcon(":/GameDataEditor Icon.png"));

    connectUIActions();
    if (m_controller.isInEditMode()) {
        setWindowTitle(tr("Edit spell"));
        ui.dialogTitle->setText(windowTitle());
        ui.pushButtonOK->setText(tr("&Apply changes"));
        if (!loadExistingSpellToForm()) {
            QTimer::singleShot(0, this, SLOT(close()));
        }
        ui.lineEditId->setEnabled(false);
    }
}

void EditSpellForm::connectUIActions() {
    connect(ui.pushButtonCancel, &QPushButton::clicked, this, &EditSpellForm::onPushButtonCancelClick);
    connect(ui.pushButtonOK, &QPushButton::clicked, this, &EditSpellForm::onPushButtonOKClick);
    connect(ui.pushButtonTexturePicker, &QPushButton::clicked, this, &EditSpellForm::onPushButtonTexturePickerClick);
}

bool EditSpellForm::loadExistingSpellToForm() {
    const auto &spellIdToEdit = m_controller.getSpellIdToEdit();
    if (spellIdToEdit.has_value()) {
        auto existingSpell = m_controller.getSpell(spellIdToEdit.value());
        if (existingSpell != nullptr) {
            ui.lineEditId->setText(existingSpell->id.c_str());
            ui.lineEditName->setText(existingSpell->name.c_str());
            ui.lineEditTextureName->setText(existingSpell->textureName.c_str());
            ui.spinBoxTextureIndex->setValue(existingSpell->textureIndex);
            ui.plainTextEditDescription->setPlainText(existingSpell->description.c_str());
            ui.spinBoxRequiredLevel->setValue(static_cast<int>(existingSpell->requiredLevel));
            ui.spinBoxMPCost->setValue(existingSpell->mpCost);
            ui.comboBoxEffectType->setCurrentIndex(static_cast<int>(existingSpell->effectType));
            ui.spinBoxMagnitude->setValue(existingSpell->magnitude);
            ui.spinBoxDurationInTurn->setValue(static_cast<int>(existingSpell->durationInTurn));
            ui.lineEditSoundEffectFilename->setText(existingSpell->soundEffectFilename.c_str());
            ui.lineEditVisualEffectId->setText(existingSpell->visualEffectId.c_str());
            ui.checkBoxAllowExploration->setChecked(existingSpell->usageContext == SpellUsageContext::BattleAndExploration);
        }
        else {
            ErrorMessage::show("Unable to load the selected spell");
            return false;
        }
    } else {
        ErrorMessage::show("Unable to fetch the spell to edit");
        return false;
    }
    return true;
}

void EditSpellForm::onPushButtonCancelClick() {
    reject();
}

void EditSpellForm::onPushButtonOKClick() {
    /*if (!m_controller.validateAttackGain(ui.lineEditAttackGain->text().toStdString())) {
        ErrorMessage::show(m_controller.getLastError());
        return;
    }*/
    auto spellInfo = std::make_unique<SpellDTO>();
    spellInfo->id = ui.lineEditId->text().toStdString();
    spellInfo->name = ui.lineEditName->text().toStdString();
    spellInfo->textureName = ui.lineEditTextureName->text().toStdString();
    spellInfo->textureIndex = ui.spinBoxTextureIndex->value();
    spellInfo->description = ui.plainTextEditDescription->toPlainText().toStdString();
    spellInfo->requiredLevel = static_cast<unsigned int>(ui.spinBoxRequiredLevel->value());
    spellInfo->mpCost = ui.spinBoxMPCost->value();
    spellInfo->effectType = static_cast<SpellEffectType>(ui.comboBoxEffectType->currentIndex());
    spellInfo->magnitude = ui.spinBoxMagnitude->value();
    spellInfo->durationInTurn = static_cast<unsigned int>(ui.spinBoxDurationInTurn->value());
    spellInfo->soundEffectFilename = ui.lineEditSoundEffectFilename->text().toStdString();
    spellInfo->visualEffectId = ui.lineEditVisualEffectId->text().toStdString();
    spellInfo->usageContext = (ui.checkBoxAllowExploration->isChecked() ? SpellUsageContext::BattleAndExploration : SpellUsageContext::BattleOnly);
    if (!m_controller.isInEditMode()) {
        if (!m_controller.addSpell(std::move(spellInfo))) {
            ErrorMessage::show(m_controller.getLastError());
            return;
        }
    } else {
        auto spellIdToEdit = m_controller.getSpellIdToEdit();
        if (spellIdToEdit.has_value()) {
            if (!m_controller.updateSpell(std::move(spellInfo), spellIdToEdit.value())) {
                ErrorMessage::show(m_controller.getLastError());
                return;
            }
        } else {
            ErrorMessage::show("Unable to fetch the spell to edit");
            return;
        }
    }
    accept();
}

void EditSpellForm::onPushButtonTexturePickerClick() {
    auto result = showTexturePicker({
            .textureName = ui.lineEditTextureName->text().toStdString(),
            .textureIndex = ui.spinBoxTextureIndex->value(),
         },
        m_controller.getTextureContainer());
    if (result.has_value()) {
        ui.lineEditTextureName->setText(result->textureName.c_str());
        ui.spinBoxTextureIndex->setValue(result->textureIndex);
    }
}

std::optional<TextureSelectionInfo> EditSpellForm::showTexturePicker(const TextureSelectionInfo &info,
                                                                     const TextureContainer &textureContainer) {
    TexturePickerForm texturePickerForm(this,
            m_controller.getResourcesPath(),
            textureContainer);
    auto selectedTexture = info.textureName;
    if (!boost::trim_copy(selectedTexture).empty()) {
        texturePickerForm.setCurrentSelection(selectedTexture,
                info.textureIndex);
    }
    if (texturePickerForm.exec() == QDialog::Accepted) {
        const auto &result = texturePickerForm.getResult();
        return TextureSelectionInfo {
            .textureName = result.textureName,
            .textureIndex = result.textureIndex,
        };
    }
    return std::nullopt;
}