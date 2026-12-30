#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "item.hpp"
#include "iTextureStore.hpp"
#include "textureContainer.hpp"
#include <boost/serialization/access.hpp>
#include <boost/serialization/shared_ptr.hpp>
#include <boost/serialization/string.hpp>
#include <boost/serialization/unordered_map.hpp>
#include <boost/serialization/version.hpp>

namespace thewarrior::models {

class ItemStore : public ITextureStore {
 public:
    ItemStore() = default;
    ~ItemStore() override = default;
    const std::string &getLastError() const;
    size_t getItemCount() const;
    std::vector<std::shared_ptr<Item>> getItems() const;
    const std::shared_ptr<const Item> findItem(const std::string &id) const;
    bool isItemExists(const std::string &id) const;
    bool isTextureUsed(const std::string &name) const override;
    bool addItem(std::shared_ptr<Item> item);
    bool replaceItem(std::string oldId, std::shared_ptr<Item> item);
    bool removeItem(const std::string &id);
    const TextureContainer &getTextureContainer() const override;
    TextureContainer &getTextureContainerForEdition() override;

 private:
    friend class boost::serialization::access;
    std::string m_lastError;
    TextureContainer m_textureContainer;
    std::unordered_map<std::string, std::shared_ptr<Item>> m_items;
    // Serialization method
    template<class Archive>
    void serialize(Archive & ar, const unsigned int) {
        ar & m_textureContainer;
        ar & m_items;
    }
};

}  // namespace thewarrior::models

BOOST_CLASS_VERSION(thewarrior::models::ItemStore, 0)
