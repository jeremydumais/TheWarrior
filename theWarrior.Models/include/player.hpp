#pragma once

#include <algorithm>
#include <memory>
#include <string>
#include <boost/serialization/access.hpp>
#include <boost/serialization/array_wrapper.hpp>
#include <boost/serialization/shared_ptr.hpp>
#include <boost/serialization/string.hpp>
#include <boost/serialization/version.hpp>
#include "inventory.hpp"
#include "levelUpResult.hpp"
#include "playerEquipment.hpp"
#include "playerStats.hpp"
#include "spell.hpp"

namespace thewarrior::models {

enum class PlayerFacing { Left, Up, Right, Down };

class Player {
  public:
    explicit Player(const std::string &name);
    virtual ~Player() = default;
    Player(const Player &) = default;
    Player(Player &&) = default;
    Player &operator=(const Player &) = default;
    Player &operator=(Player &&) = default;
    const std::string &getName() const;
    unsigned int getLevel() const;
    PlayerFacing getFacing() const;
    std::shared_ptr<Inventory> getInventory();
    PlayerEquipment &getEquipment();
    PlayerStats getStats() const;
    bool isDead() const;
    int getGold() const;
    int getExperience() const;
    bool isFacing(PlayerFacing direction);
    bool isClimbing() const;
    bool hasLearnedSpell(const Spell &spell) const;
    CharacterProgressionStats getProgressionStats() const;
    void setName(const std::string &name);
    void setLevel(unsigned int level);
    void setFacing(PlayerFacing direction);
    void setClimbing(bool isPlayerClimbing);
    void incrementLevel();
    void reduceHealth(int amount);
    void restoreHealth(int amount);
    void reduceMagicPoint(int amount);
    void restoreMagicPoint(int amount);
    void addGold(int value);
    void removeGold(int value);
    LevelUpResult addExperience(int value);

  protected:
    unsigned int m_level = 1;
    unsigned int m_maxLevel = 10;
    int m_health = 15;
    int m_maxHealth = 15;
    int m_magicPoint = 5;
    int m_maxMagicPoint = 5;
    int m_strength = 4;
    int m_agility = 4;
    int m_bonusHealthFromLevel = 10;
    int m_gold = 0;
    int m_experience = 0;

  private:
    friend class boost::serialization::access;
    Player() = default; // Needed for deserialization
    std::string m_name;
    std::shared_ptr<Inventory> m_inventory = std::make_shared<Inventory>();
    PlayerEquipment m_equipment;
    PlayerFacing m_playerFacing = PlayerFacing::Up;
    bool m_isInClimbingMode = false;
    void validateName(const std::string &name) const;
    int getMaxHealthByLevel(unsigned int level);
    int getMaxMagicPointByLevel(unsigned int level);
    int getStrengthByLevel(unsigned int level);
    int getAgilityByLevel(unsigned int level);
    int getExperienceByLevel(unsigned int level);
    static float
    getOptionalArmorItemDefense(const boost::optional<ArmorItem> &item);
    template <class Archive>
    void loadMagicPoints(Archive &ar, unsigned int version) {
        if (version == 0) {
            m_maxMagicPoint = getMaxMagicPointByLevel(m_level);
            m_magicPoint = m_maxMagicPoint;
            return;
        }
        ar & m_magicPoint;
        ar & m_maxMagicPoint;
        const bool isMPFull = m_magicPoint == m_maxMagicPoint;
        const int maxMagicPointForLevel = getMaxMagicPointByLevel(m_level);
        if (maxMagicPointForLevel != m_maxMagicPoint) {
            m_maxMagicPoint = maxMagicPointForLevel;
            if (m_magicPoint < m_maxMagicPoint && isMPFull) {
                m_magicPoint = m_maxMagicPoint;
            }
            m_magicPoint = std::min(m_magicPoint, m_maxMagicPoint);
        }
    }
    // Serialization methods
    template <class Archive>
    void save(Archive &ar, const unsigned int version) const {
        ar & m_name;
        ar & m_level;
        ar & m_maxLevel;
        ar & m_health;
        ar & m_maxHealth;
        ar & m_strength;
        ar & m_agility;
        ar & m_bonusHealthFromLevel;
        ar & m_gold;
        ar & m_experience;
        ar & m_playerFacing;
        ar & m_isInClimbingMode;
        ar &*m_inventory;
        ar & m_equipment;
        if (version >= 1) {
            ar & m_magicPoint;
            ar & m_maxMagicPoint;
        }
    }

    template <class Archive>
    void load(Archive &ar, const unsigned int version) {
        ar & m_name;
        ar & m_level;
        ar & m_maxLevel;
        ar & m_health;
        ar & m_maxHealth;
        ar & m_strength;
        ar & m_agility;
        ar & m_bonusHealthFromLevel;
        ar & m_gold;
        ar & m_experience;
        ar & m_playerFacing;
        ar & m_isInClimbingMode;
        ar &*m_inventory;
        ar & m_equipment;
        loadMagicPoints(ar, version);
    }

    BOOST_SERIALIZATION_SPLIT_MEMBER()
};

} // namespace thewarrior::models

BOOST_CLASS_VERSION(thewarrior::models::Player, 1)
