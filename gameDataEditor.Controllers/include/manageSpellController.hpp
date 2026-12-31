#pragma once

#include <memory>
#include <string>
#include <optional>
#include "spell.hpp"
#include "spellStore.hpp"
#include "spellEffectType.hpp"
#include "spellUsageContext.hpp"
#include "textureContainer.hpp"


namespace gamedataeditor::controllers {

struct SpellDTO {
    std::string id;
    std::string name;
    std::string textureName;
    int textureIndex;
    std::string description;
    unsigned int requiredLevel;
    thewarrior::models::SpellEffectType effectType;
    int mpCost;
    int magnitude;
    unsigned int durationInTurn;
    std::string soundEffectFilename;
    std::string visualEffectId;
    thewarrior::models::SpellUsageContext usageContext;
};

class ManageSpellController {
 public:
    explicit ManageSpellController(const std::string &resourcesPath,
        std::shared_ptr<thewarrior::models::SpellStore> spellStore,
        std::optional<std::string> spellIdToEdit);
    bool isInEditMode() const;
    const std::optional<std::string> &getSpellIdToEdit() const;
    const std::string &getLastError() const;
    const std::string &getResourcesPath() const;
    const thewarrior::models::TextureContainer &getTextureContainer() const;
    std::unique_ptr<SpellDTO> getSpell(const std::string &id) const;
    bool addSpell(std::unique_ptr<SpellDTO> spellInfo);
    bool updateSpell(std::unique_ptr<SpellDTO> spellInfo,
                    const std::string &oldSpellId);
    bool deleteSpell(const std::string &spellId);

 private:
    std::string m_lastError;
	const std::string &m_resourcesPath;
    std::shared_ptr<thewarrior::models::SpellStore> m_spellStore;
    std::optional<std::string> m_spellIdToEdit;
    std::shared_ptr<thewarrior::models::Spell> spellDTOToSpell(std::unique_ptr<SpellDTO> dto);

};

}  // namespace gamedataeditor::controllers
