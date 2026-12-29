#pragma once

#include <memory>
#include <string>
#include <boost/optional.hpp>
#include <boost/serialization/access.hpp>
#include <boost/serialization/version.hpp>
#include "itemStore.hpp"
#include "spellStore.hpp"

namespace thewarrior::models {

class GameData {
 public:
    const std::string &getLastError() const;
    const ItemStore &getItemStore() const;
    const SpellStore &getSpellStore() const;
    std::shared_ptr<ItemStore> getItemStoreForEdition();
    std::shared_ptr<SpellStore> getSpellStoreForEdition();
    void setItemStore(const ItemStore &store);
    void setSpellStore(const SpellStore &store);

 private:
    friend class boost::serialization::access;
    std::shared_ptr<ItemStore> m_itemStore = std::make_shared<ItemStore>();
    std::shared_ptr<SpellStore> m_spellStore = std::make_shared<SpellStore>();
    std::string m_lastError;

    // Serialization method
    template<class Archive>
    void serialize(Archive & ar, const unsigned int version) {
        ar & *m_itemStore;
        if (version >= 2) {
            ar & m_spellStore;
        }
    }
};

}  // namespace thewarrior::models


BOOST_CLASS_VERSION(thewarrior::models::GameData, 2)
