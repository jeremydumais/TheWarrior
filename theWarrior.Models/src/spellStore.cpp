#include <algorithm>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <boost/algorithm/string.hpp>
#include <boost/algorithm/string/case_conv.hpp>
#include "spellStore.hpp"
#include "spell.hpp"

using namespace boost::algorithm;

namespace thewarrior::models {

const std::string &SpellStore::getLastError() const { return m_lastError; }

size_t SpellStore::getSpellCount() const { return m_spells.size(); }

std::vector<std::shared_ptr<Spell>> SpellStore::getSpells() const {
    std::vector<std::shared_ptr<Spell>> retval{};
    std::ranges::transform(m_spells, 
        std::back_inserter(retval),
        [](const auto &entry) {
            return entry.second;
        });
    std::ranges::sort(retval,
              [](const std::shared_ptr<Spell> &a, const std::shared_ptr<Spell> &b) {
                  return a->getId() < b->getId();
              });
    return retval;
}

std::shared_ptr<const Spell> SpellStore::findSpell(const std::string &id) const {
    const auto iter = m_spells.find(to_upper_copy(id));
    if (iter != m_spells.end()) {
        return iter->second;
    }
    return nullptr;
}

bool SpellStore::isSpellExists(const std::string &id) const {
    return this->findSpell(id) != nullptr; 
}

std::vector<std::shared_ptr<const Spell>> SpellStore::getSpellsForLevel(unsigned int level) const {
    std::vector<std::shared_ptr<const Spell>> result;

    for (const auto &spell : getSpells()) {
        if (spell->isUnlockedAtLevel(level)) {
            result.push_back(spell);
        }
    }

    return result;
}

bool SpellStore::isTextureUsed(const std::string &name) const {
    return std::ranges::any_of(m_spells, [&name](const auto &entry) {
        return entry.second->getTextureName() == name;
    });
}

std::vector<std::shared_ptr<const Spell>> SpellStore::getNewlyUnlockedSpells(unsigned int previousLevel,
                                                                        unsigned int currentLevel) const {
    std::vector<std::shared_ptr<const Spell>> result;

    if (currentLevel <= previousLevel) {
        return result;
    }

    for (const auto &spell : getSpells()) {
        if (!spell->isUnlockedAtLevel(previousLevel) && spell->isUnlockedAtLevel(currentLevel)) {
            result.push_back(spell);
        }
    }

    return result;    
}

bool SpellStore::addSpell(const std::shared_ptr<Spell> &spell) {
    m_lastError.clear();
    if (!spell) {
        m_lastError = "Cannot add a null spell.";
        return false;
    }
    const auto key = to_upper_copy(spell->getId());
    if (m_spells.contains(key)) {
        m_lastError = "A spell with ID '" + spell->getId() + "' already exists.";
        return false;
    }
    if (hasSpellName(spell->getName())) {
        m_lastError = "A spell named '" + spell->getName() + "' already exists.";
        return false;
    }
    m_spells.try_emplace(key, spell);
    return true;
}

bool SpellStore::replaceSpell(const std::string &oldId, const std::shared_ptr<Spell> &spell) {
    m_lastError.clear();
    if (!spell) {
        m_lastError = "Cannot replace a spell with a null spell.";
        return false;
    }
    const auto oldKey = to_upper_copy(oldId);
    const auto iter = m_spells.find(oldKey);
    if (iter == m_spells.end()) {
        m_lastError = "Cannot replace spell with ID '" + oldId + "' because it does not exist.";
        return false;
    }
    const auto newKey = to_upper_copy(spell->getId());
    if (newKey != oldKey && m_spells.contains(newKey)) {
        m_lastError = "A spell with ID '" + spell->getId() + "' already exists.";
        return false;
    }
    if (hasSpellName(spell->getName(), &oldKey)) {
        m_lastError = "A spell named '" + spell->getName() + "' already exists.";
        return false;
    }
    if (newKey == oldKey) {
        iter->second = spell;
        return true;
    }
    m_spells.try_emplace(newKey, spell);
    m_spells.erase(oldKey);
    return true;
}

bool SpellStore::hasSpellName(const std::string &name, const std::string *excludedId) const {
    const auto trimmedName = trim_copy(name);
    return std::ranges::any_of(m_spells, [&](const auto &entry) {
        return (!excludedId || entry.first != *excludedId) &&
               iequals(trim_copy(entry.second->getName()), trimmedName);
    });
}

bool SpellStore::removeSpell(const std::string &id) {
    m_lastError.clear();
    if (m_spells.erase(to_upper_copy(id)) == 0) {
        m_lastError = "Cannot remove spell with ID '" + id + "' because it does not exist.";
        return false;
    }
    return true;
}

const TextureContainer &SpellStore::getTextureContainer() const {
    return m_textureContainer;
}

TextureContainer &SpellStore::getTextureContainerForEdition() {
    return m_textureContainer;
}

} // namespace thewarrior::models
