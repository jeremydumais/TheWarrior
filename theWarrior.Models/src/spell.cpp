#include <string>
#include <boost/algorithm/string.hpp>
#include "spell.hpp"
#include "spellEffectType.hpp"
#include "spellUsageContext.hpp"

using boost::algorithm::trim_copy;

namespace thewarrior::models {
 
void validateSpellId(const std::string &id);
void validateSpellName(const std::string &name);
void validateSpellDescription(const std::string &description);      
void validateSpellMPCost(int mpCost);
void validateSpellMagnitude(int magnitude);
    
Spell::Spell(const SpellCreationInfo &spellInfo)
    : m_id(spellInfo.id),
      m_name(spellInfo.name),
      m_description(spellInfo.description),
      m_requiredLevel(spellInfo.requiredLevel),
      m_effectType(spellInfo.effectType),
      m_mpCost(spellInfo.mpCost),
      m_magnitude(spellInfo.magnitude),
      m_durationInTurn(spellInfo.durationInTurn),
      m_usageContext(spellInfo.usageContext) {
    validateSpellId(m_id);
    validateSpellName(m_name);
    validateSpellDescription(m_description);
    validateSpellMPCost(m_mpCost);
    validateSpellMagnitude(m_magnitude);
}

// Used only for Boost Serialization
Spell::Spell()
    : m_id("tmp999"),
      m_name("<temp spell>"),
      m_description("tmp") {}

const std::string &Spell::getId() const { return m_id; }
const std::string &Spell::getName() const { return m_name; }
const std::string &Spell::getDescription() const { return m_description; }
unsigned int Spell::getRequiredLevel() const { return m_requiredLevel; }
SpellEffectType Spell::getEffectType() const { return m_effectType; }
int Spell::getMpCost() const { return m_mpCost; }
int Spell::getMagnitude() const { return m_magnitude; }
unsigned int Spell::getDurationInTurn() const { return m_durationInTurn; }
SpellUsageContext Spell::getUsageContext() const { return m_usageContext; }

void Spell::setId(const std::string &id) { 
    validateSpellId(id);
    m_id = id; 
}

void Spell::setName(const std::string &name) { 
    validateSpellName(name);
    m_name = name; 
}

void Spell::setDescription(const std::string &description) { 
    validateSpellDescription(description);
    m_description = description; 
}

void Spell::setRequiredLevel(unsigned int requiredLevel) { m_requiredLevel = requiredLevel; }
void Spell::setEffectType(SpellEffectType effectType) { m_effectType = effectType; }

void Spell::setMpCost(int mpCost) { 
    validateSpellMPCost(mpCost);
    m_mpCost = mpCost; 
}

void Spell::setMagnitude(int magnitude) { 
    validateSpellMagnitude(magnitude);
    m_magnitude = magnitude; 
}

void Spell::setDurationInTurn(unsigned int durationInTurn) { m_durationInTurn = durationInTurn; }
void Spell::setUsageContext(SpellUsageContext usageContext) { m_usageContext = usageContext; }

void validateSpellId(const std::string &id) {
    std::string sanitizedId { trim_copy(id) };
    if (sanitizedId.empty()) {
        throw std::invalid_argument("id cannot be empty.");
    }
    if (sanitizedId.length() != 6) {
        throw std::invalid_argument("id must be 6 characters long.");
    }
}

void validateSpellName(const std::string &name) {
    if (trim_copy(name).empty()) {
        throw std::invalid_argument("name cannot be empty.");
    }
}

void validateSpellDescription(const std::string &description) {
    if (trim_copy(description).empty()) {
        throw std::invalid_argument("description cannot be empty.");
    }
}

void validateSpellMPCost(int mpCost) {
    if (mpCost < 0) {
        throw std::invalid_argument("mp cost must be a positive number.");
    }
}

void validateSpellMagnitude(int magnitude) {
    if (magnitude < 0) {
        throw std::invalid_argument("magnitude must be a positive number.");
    }
}

}  // namespace thewarrior::models
