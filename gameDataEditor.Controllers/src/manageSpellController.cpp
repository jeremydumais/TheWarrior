#include <memory>
#include <optional>
#include <string>
#include <utility>
#include "manageSpellController.hpp"
#include "spell.hpp"
#include "spellStore.hpp"

using thewarrior::models::Spell;
using thewarrior::models::SpellCreationInfo;
using thewarrior::models::SpellStore;

namespace gamedataeditor::controllers {

ManageSpellController::ManageSpellController(const std::string &resourcesPath,
                                             std::shared_ptr<SpellStore> spellStore,
                                             std::optional<std::string> spellIdToEdit)
    : m_resourcesPath(resourcesPath),
      m_spellStore(std::move(spellStore)),
      m_spellIdToEdit(std::move(spellIdToEdit)) {
}

bool ManageSpellController::isInEditMode() const {
    return m_spellIdToEdit.has_value();
}

const std::optional<std::string> &ManageSpellController::getSpellIdToEdit() const {
    return m_spellIdToEdit;
}


const std::string &ManageSpellController::getLastError() const {
    return m_lastError;
}
    
const std::string &ManageSpellController::getResourcesPath() const {
    return m_resourcesPath;
}


const thewarrior::models::TextureContainer &ManageSpellController::getTextureContainer() const {
    return m_spellStore->getTextureContainer();
}

std::unique_ptr<SpellDTO> ManageSpellController::getSpell(const std::string &id) const {
    auto spell = m_spellStore->findSpell(id);
    if (spell != nullptr) {
        auto retval = std::make_unique<SpellDTO>();
        retval->id = spell->getId();
        retval->name = spell->getName();
        retval->textureName = spell->getTextureName();
        retval->textureIndex = spell->getTextureIndex();
        retval->description = spell->getDescription();
        retval->requiredLevel = spell->getRequiredLevel();
        retval->effectType = spell->getEffectType();
        retval->mpCost = spell->getMpCost();
        retval->magnitude = spell->getMagnitude();
        retval->durationInTurn = spell->getDurationInTurn();
        retval->soundEffectFilename = spell->getSoundEffectFilename();
        retval->visualEffectId = spell->getVisualEffectId();
        retval->usageContext = spell->getUsageContext();
        return retval;
    }
    return nullptr;
}

bool ManageSpellController::addSpell(std::unique_ptr<SpellDTO> spellInfo) {
    std::shared_ptr<Spell> newSpell = spellDTOToSpell(std::move(spellInfo));
    if (newSpell == nullptr) {
        return false;
    }
    if (!m_spellStore->addSpell(newSpell)) {
        m_lastError = m_spellStore->getLastError();
        return false;
    }
    return true;
}

bool ManageSpellController::updateSpell(std::unique_ptr<SpellDTO> spellInfo,
                                        const std::string &oldSpellId) {
    if (spellInfo == nullptr) {
        m_lastError = "No spellInfo structure has been provided.";
        return false;
    }
    std::shared_ptr<Spell> updateSpell = spellDTOToSpell(std::move(spellInfo));
    if (updateSpell == nullptr) {
        return false;
    }
    if (!m_spellStore->replaceSpell(oldSpellId, updateSpell)) {
        m_lastError = m_spellStore->getLastError();
        return false;
    }
    return true;
}

bool ManageSpellController::deleteSpell(const std::string &spellId) {
    if (!m_spellStore->removeSpell(spellId)) {
        m_lastError = m_spellStore->getLastError();
        return false;
    }
    return true;
}

std::shared_ptr<Spell> ManageSpellController::spellDTOToSpell(std::unique_ptr<SpellDTO> dto) {
    SpellCreationInfo creationInfo = {
        .id = dto->id,
        .name =  dto->name,
        .textureName = dto->textureName,
        .textureIndex = dto->textureIndex,
        .description = dto->description,
        .requiredLevel = dto->requiredLevel,
        .effectType = dto->effectType,
        .mpCost = dto->mpCost,
        .magnitude = dto->magnitude,
        .durationInTurn = dto->durationInTurn,
        .soundEffectFilename = dto->soundEffectFilename,
        .visualEffectId = dto->visualEffectId,
        .usageContext = dto->usageContext,
    };
    std::shared_ptr<Spell> updateSpell = nullptr;
    try {
        updateSpell = std::make_shared<Spell>(creationInfo);
    }
    catch(const std::invalid_argument &err) {
        m_lastError = err.what();
    }
    return updateSpell;
}

}  // namespace gamedataeditor::controllers
