#include <memory>
#include <string>
#include "gameData.hpp"
#include "itemStore.hpp"
#include "spellStore.hpp"

namespace thewarrior::models {

const std::string &GameData::getLastError() const {
    return m_lastError;
}

const ItemStore &GameData::getItemStore() const {
    return *m_itemStore;
}

const SpellStore &GameData::getSpellStore() const {
    return *m_spellStore;
}

std::shared_ptr<ItemStore> GameData::getItemStoreForEdition() {
    return m_itemStore;
}

std::shared_ptr<SpellStore> GameData::getSpellStoreForEdition() {
    return m_spellStore;
}
    
void GameData::setItemStore(const ItemStore &store) {
    *m_itemStore = store;
}

void GameData::setSpellStore(const SpellStore &store) {
    *m_spellStore = store;
}

}  // namespace thewarrior::models
