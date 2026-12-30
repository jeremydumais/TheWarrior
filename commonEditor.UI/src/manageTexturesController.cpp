#include <algorithm>
#include <memory>
#include "manageTexturesController.hpp"
#include "iTextureStore.hpp"
#include "textureContainer.hpp"
#include "textureDTO.hpp"
#include "textureInfo.hpp"


using thewarrior::models::ITextureStore;
using thewarrior::models::Texture;
using thewarrior::models::TextureContainer;
using thewarrior::models::TextureInfo;

namespace commoneditor::ui {

ManageTextureController::ManageTextureController(
    TextureContainer &textureContainer)
    : m_textureContainer(textureContainer) {}

ManageTextureController::ManageTextureController(const std::shared_ptr<ITextureStore> &textureStore)
    : m_textureContainer(textureStore->getTextureContainerForEdition()),
      m_textureStore(textureStore) {}

const std::string &ManageTextureController::getLastError() const {
    return m_lastError;
}

bool ManageTextureController::isDirty() const { return m_isDirty; }

std::vector<std::string> ManageTextureController::getTexturesNames() const {
    std::vector<std::string> textureNames;
    const auto &textures{m_textureContainer.getTextures()};
    transform(textures.begin(), textures.end(),
              std::back_inserter(textureNames),
              [](const Texture &x) { return x.getName(); });
    return textureNames;
}

std::unique_ptr<TextureDTO>
ManageTextureController::getTextureByName(const std::string &name) const {
    auto texture = m_textureContainer.getTextureByName(name);
    if (texture.has_value()) {
        return std::make_unique<TextureDTO>(TextureDTO {
            texture->get().getName(),
            texture->get().getFilename(),
            texture->get().getWidth(),
            texture->get().getHeight(),
            texture->get().getTileWidth(),
            texture->get().getTileHeight(),
        });
    }
    return nullptr;
}
    
bool ManageTextureController::isTextureAlreadyUsed(const std::string &name) const {
    return m_textureStore->isTextureUsed(name);
}

void ManageTextureController::setDirty() { m_isDirty = true; }

bool ManageTextureController::addTexture(std::unique_ptr<TextureDTO> info) {
    auto textureCreationInfo = createTextureInfoFromDTO(std::move(info));
    if (!textureCreationInfo.has_value()) {
        return false;
    }
    return m_textureContainer.addTexture(textureCreationInfo.value());
}

bool ManageTextureController::replaceTexture(
    const std::string &name, std::unique_ptr<TextureDTO> updatedTexture) {
    auto textureUpdatedInfo =
        createTextureInfoFromDTO(std::move(updatedTexture));
    if (!textureUpdatedInfo.has_value()) {
        return false;
    }
    return m_textureContainer.replaceTexture(name, textureUpdatedInfo.value());
}

bool ManageTextureController::removeTexture(const std::string &name) {
    m_lastError.clear();
    if (m_textureStore != nullptr && m_textureStore->isTextureUsed(name)) {
        m_lastError = "The texture is used by an item.";
        return false;
    }
    if (!m_textureContainer.removeTexture(name)) {
        m_lastError = m_textureContainer.getLastError();
        return false;
    }
    return true;
}

std::optional<TextureInfo> ManageTextureController::createTextureInfoFromDTO(
    std::unique_ptr<TextureDTO> textureDTO) {
    if (textureDTO == nullptr) {
        m_lastError = "textureDTO must be provided.";
        return std::nullopt;
    }
    return TextureInfo{
        .name = textureDTO->name,
        .filename = textureDTO->filename,
        .width = textureDTO->width,
        .height = textureDTO->height,
        .tileWidth = textureDTO->tileWidth,
        .tileHeight = textureDTO->tileHeight,
    };
}

} // namespace commoneditor::ui
