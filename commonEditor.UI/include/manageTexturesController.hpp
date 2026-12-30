#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "iTextureStore.hpp"
#include "textureContainer.hpp"
#include "textureDTO.hpp"

namespace thewarrior::models {
class ItemStore;
}

namespace commoneditor::ui {

class ManageTextureController {
 public:
    explicit ManageTextureController(thewarrior::models::TextureContainer &textureContainer);
    explicit ManageTextureController(const std::shared_ptr<thewarrior::models::ITextureStore> &textureStore);
    const std::string &getLastError() const;
    bool isDirty() const;
    std::vector<std::string> getTexturesNames() const;
    std::unique_ptr<commoneditor::ui::TextureDTO> getTextureByName(const std::string &name) const;
    bool isTextureAlreadyUsed(const std::string &name) const;
    void setDirty();
    bool addTexture(std::unique_ptr<commoneditor::ui::TextureDTO> info);
    bool replaceTexture(const std::string &name, std::unique_ptr<commoneditor::ui::TextureDTO>  updatedTexture);
    bool removeTexture(const std::string &name);

 private:
    std::string m_lastError;
    bool m_isDirty = false;
    thewarrior::models::TextureContainer &m_textureContainer;
    std::shared_ptr<thewarrior::models::ITextureStore> m_textureStore = nullptr;
    std::optional<thewarrior::models::TextureInfo> createTextureInfoFromDTO(std::unique_ptr<commoneditor::ui::TextureDTO> textureDTO);
};

}  // namespace commoneditor::ui
