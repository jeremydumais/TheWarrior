#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <boost/serialization/access.hpp>
#include <boost/serialization/string.hpp>
#include <boost/serialization/version.hpp>
#include "iTextureStore.hpp"
#include "spell.hpp"
#include "textureContainer.hpp"

namespace thewarrior::models {

class SpellStore : public ITextureStore {
 public:
    SpellStore() = default;
    ~SpellStore() override = default;
    const std::string &getLastError() const;
    size_t getSpellCount() const;
    std::vector<std::shared_ptr<Spell>> getSpells() const;
    std::shared_ptr<const Spell> findSpell(const std::string &id) const;
    bool isSpellExists(const std::string &id) const;
    std::vector<std::shared_ptr<const Spell>> getSpellsForLevel(unsigned int level) const;
    bool isTextureUsed(const std::string &name) const override;
    std::vector<std::shared_ptr<const Spell>> getNewlyUnlockedSpells(unsigned int previousLevel,
                                                                     unsigned int currentLevel) const;
    bool addSpell(const std::shared_ptr<Spell> &spell);
    bool replaceSpell(const std::string &oldId, const std::shared_ptr<Spell> &spell);
    bool removeSpell(const std::string &id);
    const TextureContainer &getTextureContainer() const override;
    TextureContainer &getTextureContainerForEdition() override;

 private:
    friend class boost::serialization::access;
    std::string m_lastError;
    TextureContainer m_textureContainer;
    std::unordered_map<std::string, std::shared_ptr<Spell>> m_spells;
    bool hasSpellName(const std::string &name, const std::string *excludedId = nullptr) const;
    // Serialization method
    template<class Archive>
    void serialize(Archive & ar, const unsigned int /*version*/) {
        ar & m_textureContainer;
        ar & m_spells;
    }
};

}  // namespace thewarrior::models

BOOST_CLASS_VERSION(thewarrior::models::SpellStore, 0)
