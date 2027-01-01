#include <string>
#include <boost/algorithm/string.hpp>
#include "spell.hpp"
#include "spellEffectType.hpp"
#include "spellUsageContext.hpp"

using boost::algorithm::trim_copy;

namespace thewarrior::models {
 
void validateSpellId(const std::string &id);
void validateSpellName(const std::string &name);
void validateSpellTextureName(const std::string &textureName);
void validateSpellTextureIndex(int textureIndex);
void validateSpellDescription(const std::string &description);      
void validateSpellMPCost(int mpCost);
void validateSpellMagnitude(int magnitude);
void validateSpellEffectAndUsageRestrictions(SpellEffectType effectType, SpellUsageContext usageContext);
    
Spell::Spell(const SpellCreationInfo &spellInfo)
    : m_id(spellInfo.id),
      m_name(spellInfo.name),
      m_textureName(spellInfo.textureName),
      m_textureIndex(spellInfo.textureIndex),
      m_description(spellInfo.description),
      m_requiredLevel(spellInfo.requiredLevel),
      m_effectType(spellInfo.effectType),
      m_mpCost(spellInfo.mpCost),
      m_magnitude(spellInfo.magnitude),
      m_durationInTurn(spellInfo.durationInTurn),
      m_soundEffectFilename(spellInfo.soundEffectFilename),
      m_visualEffectId(spellInfo.visualEffectId),
      m_usageContext(spellInfo.usageContext) {
    validateSpellId(m_id);
    validateSpellName(m_name);
    validateSpellTextureName(m_textureName);
    validateSpellTextureIndex(m_textureIndex);
    validateSpellDescription(m_description);
    validateSpellMPCost(m_mpCost);
    validateSpellMagnitude(m_magnitude);
    validateSpellEffectAndUsageRestrictions(m_effectType, m_usageContext);
}

// Used only for Boost Serialization
Spell::Spell()
    : m_id("tmp999"),
      m_name("<temp spell>"),
      m_textureName("tmp"),
      m_textureIndex(0),
      m_description("tmp"),
      m_usageContext(SpellUsageContext::BattleOnly) {}

const std::string &Spell::getId() const { return m_id; }
const std::string &Spell::getName() const { return m_name; }
const std::string &Spell::getTextureName() const { return m_textureName; }
int Spell::getTextureIndex() const { return m_textureIndex; }
const std::string &Spell::getDescription() const { return m_description; }
unsigned int Spell::getRequiredLevel() const { return m_requiredLevel; }
SpellEffectType Spell::getEffectType() const { return m_effectType; }
int Spell::getMpCost() const { return m_mpCost; }
int Spell::getMagnitude() const { return m_magnitude; }
unsigned int Spell::getDurationInTurn() const { return m_durationInTurn; }
const std::string &Spell::getSoundEffectFilename() const { return m_soundEffectFilename; }
const std::string &Spell::getVisualEffectId() const { return m_visualEffectId; }
SpellUsageContext Spell::getUsageContext() const { return m_usageContext; }
bool Spell::isUnlockedAtLevel(unsigned int level) const { return level >= m_requiredLevel; }

void Spell::setId(const std::string &id) { 
    validateSpellId(id);
    m_id = id; 
}

void Spell::setName(const std::string &name) { 
    validateSpellName(name);
    m_name = name; 
}

void Spell::setTextureName(const std::string &name) {
    validateSpellTextureName(name);
    m_textureName = name;
}

void Spell::setTextureIndex(const int index) {
    validateSpellTextureIndex(index);
    m_textureIndex = index;
}

void Spell::setDescription(const std::string &description) { 
    validateSpellDescription(description);
    m_description = description; 
}

void Spell::setRequiredLevel(unsigned int requiredLevel) { m_requiredLevel = requiredLevel; }
void Spell::setEffectType(SpellEffectType effectType) { 
    validateSpellEffectAndUsageRestrictions(effectType, m_usageContext);
    m_effectType = effectType; 
}

void Spell::setMpCost(int mpCost) { 
    validateSpellMPCost(mpCost);
    m_mpCost = mpCost; 
}

void Spell::setMagnitude(int magnitude) { 
    validateSpellMagnitude(magnitude);
    m_magnitude = magnitude; 
}

void Spell::setDurationInTurn(unsigned int durationInTurn) { m_durationInTurn = durationInTurn; }
void Spell::setSoundEffectFilename(const std::string &filename) { m_soundEffectFilename = filename; }
void Spell::setVisualdEffectId(const std::string &visualEffectId) { m_visualEffectId = visualEffectId; }

void Spell::setUsageContext(SpellUsageContext usageContext) { 
    validateSpellEffectAndUsageRestrictions(m_effectType, usageContext);
    m_usageContext = usageContext; 
}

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

void validateSpellTextureName(const std::string &textureName) {
    if (trim_copy(textureName).empty()) {
        throw std::invalid_argument("textureName cannot be empty.");
    }
}

void validateSpellTextureIndex(const int textureIndex) {
    if (textureIndex < 0) {
        throw std::invalid_argument("textureIndex must be a positive number.");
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

void validateSpellEffectAndUsageRestrictions(SpellEffectType effectType, SpellUsageContext usageContext) {
    if (usageContext == SpellUsageContext::BattleAndExploration && (effectType == SpellEffectType::DirectDamage || effectType == SpellEffectType::TemporaryDefense)) {
        throw std::invalid_argument("direct damage and temporary Defense cannot be used in exploration mode");
    }
}

}  // namespace thewarrior::models
