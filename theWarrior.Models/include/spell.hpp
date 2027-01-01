#pragma once

#include <string>
#include <boost/serialization/access.hpp>
#include <boost/serialization/nvp.hpp>
#include <boost/serialization/string.hpp>
#include <boost/serialization/version.hpp>
#include "spellEffectType.hpp"
#include "spellUsageContext.hpp"

namespace thewarrior::models {

struct SpellCreationInfo {
    std::string id;
    std::string name;
    std::string textureName;
    int textureIndex;
    std::string description;
    unsigned int requiredLevel;
    SpellEffectType effectType;
    int mpCost;
    int magnitude;
    unsigned int durationInTurn;
    std::string soundEffectFilename;
    std::string visualEffectId;
    SpellUsageContext usageContext;
};

class Spell {
 public:
    Spell();  // Used only for Boost Serialization
    explicit Spell(const SpellCreationInfo &spellInfo);
    const std::string &getId() const;
    const std::string &getName() const;
    const std::string &getTextureName() const;
    int getTextureIndex() const;
    const std::string &getDescription() const;
    unsigned int getRequiredLevel() const;
    SpellEffectType getEffectType() const;
    int getMpCost() const;
    int getMagnitude() const;
    unsigned int getDurationInTurn() const;
    const std::string &getSoundEffectFilename() const;
    const std::string &getVisualEffectId() const;
    SpellUsageContext getUsageContext() const;
    bool isUnlockedAtLevel(unsigned int level) const;

    void setId(const std::string &id);
    void setName(const std::string &name);
    void setTextureName(const std::string &name);
    void setTextureIndex(int index);
    void setDescription(const std::string &description);
    void setRequiredLevel(unsigned int requiredLevel);
    void setEffectType(SpellEffectType effectType);
    void setMpCost(int mpCost);
    void setMagnitude(int magnitude);
    void setDurationInTurn(unsigned int durationInTurn);
    void setSoundEffectFilename(const std::string &filename);
    void setVisualdEffectId(const std::string &visualEffectId);
    void setUsageContext(SpellUsageContext usageContext);

 private:
    friend class boost::serialization::access;
    std::string m_id;
    std::string m_name;
    std::string m_textureName;
    int m_textureIndex;
    std::string m_description;
    unsigned int m_requiredLevel;
    SpellEffectType m_effectType;
    int m_mpCost;
    int m_magnitude;
    unsigned int m_durationInTurn;
    std::string m_soundEffectFilename;
    std::string m_visualEffectId;
    SpellUsageContext m_usageContext; 
       
    // Serialization method
    template<class Archive>
    void serialize(Archive & ar, const unsigned int /*version*/) {
        ar & m_id;
        ar & m_name;
        ar & m_textureName;
        ar & m_textureIndex;
        ar & m_description;
        ar & m_requiredLevel;
        ar & m_effectType;
        ar & m_mpCost;
        ar & m_magnitude;
        ar & m_durationInTurn;
        ar & m_soundEffectFilename;
        ar & m_visualEffectId;
        ar & m_usageContext;
    }
};

}  // namespace thewarrior::models

BOOST_CLASS_VERSION(thewarrior::models::Spell, 1)
