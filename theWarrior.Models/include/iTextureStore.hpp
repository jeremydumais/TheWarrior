#pragma once

#include <string>
#include "textureContainer.hpp"

namespace thewarrior::models {

class ITextureStore {
 public:
    virtual ~ITextureStore() = default;
    virtual const TextureContainer &getTextureContainer() const = 0;
    virtual TextureContainer &getTextureContainerForEdition() = 0;
    virtual bool isTextureUsed(const std::string &name) const = 0;
};

}  // namespace thewarrior::models
