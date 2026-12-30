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

        /*auto retval = std::make_unique<SpellDTO>();
        retval->id = weaponItem->getId();
        retval->name = weaponItem->getName();
        retval->textureName = weaponItem->getTextureName();
        retval->textureIndex = weaponItem->getTextureIndex();
        retval->optionalDescription = weaponItem->getOptionalDescription();
        retval->defaultBuyPrice = weaponItem->getDefaultBuyPrice();
        retval->defaultSellPrice = weaponItem->getDefaultSellPrice();
        retval->attackGain = weaponItem->getAttackGain();
        retval->slotInBodyPartIndex = static_cast<int>(weaponItem->getSlotInBodyPart());
        return retval;*/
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
