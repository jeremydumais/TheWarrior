#pragma once

namespace thewarrior::models {

struct CharacterProgressionStats {
    unsigned int level = 1;
    int maxHealth;
    int maxMagicPoints;
    int strength;
    int agility;
};

struct LevelUpResult {
    CharacterProgressionStats previous;
    CharacterProgressionStats current;

    bool didLevelUp() const {
        return current.level > previous.level;
    }

    int getMaxHealthGain() const {
        return current.maxHealth - previous.maxHealth;
    }

    int getMaxMagicPointsGain() const {
        return current.maxMagicPoints - previous.maxMagicPoints;
    }

    int getStrengthGain() const {
        return current.strength - previous.strength;
    }

    int getAgilityGain() const {
        return current.agility - previous.agility;
    }
};

}  // namespace thewarrior::models
