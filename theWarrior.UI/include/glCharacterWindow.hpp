#pragma once

#include <SDL2/SDL_events.h>
#include <map>
#include <memory>
#include <string>
#include "glPlayer.hpp"
#include "glPopupWindow.hpp"
#include "glTextService.hpp"
#include "glTexture.hpp"
#include "inputDevicesState.hpp"
#include "itemStore.hpp"
#include "menuSounds.hpp"
#include "point.hpp"

namespace thewarrior::ui {

class GLCharacterWindow : public GLPopupWindow {
 public:
    GLCharacterWindow();
    ~GLCharacterWindow() override = default;
    void initialize(const std::string &resourcePath,
                    std::shared_ptr<GLPlayer> glPlayer,
                    std::shared_ptr<GLTextService> textService,
                    std::shared_ptr<thewarrior::models::ItemStore> itemStore,
                    const std::map<std::string, unsigned int> *texturesGLItemStore,
                    std::shared_ptr<InputDevicesState> inputDevicesState);
    void update();
    void generateGLElements();
    void render();
    void gameWindowSizeChanged(const thewarrior::models::Size<> &size);

 protected:
    std::shared_ptr<GLPlayer> m_glPlayer;
    std::shared_ptr<thewarrior::models::ItemStore> m_itemStore;
    const std::map<std::string, unsigned int> *m_texturesGLItemStore;
    GLTexture m_characterWindowIconsGLTexture = {
      .texture = thewarrior::models::Texture(thewarrior::models::TextureInfo {
         .name =  "characterWindow", 
         .filename = "character_window.png", 
         .width = 32, 
         .height = 32, 
         .tileWidth = 32, 
         .tileHeight = 32,
      }), 
      .glTextureId = 0,
    };
    std::shared_ptr<InputDevicesState> m_inputDevicesState = nullptr;
    MenuSounds m_menuSounds;
    GLTexture m_slotsGLTexture;
    void addSlot(thewarrior::models::Point<float> location);
    void addItemToSlot(const thewarrior::models::Item *item, thewarrior::models::Point<float> location);
};

}  // namespace thewarrior::ui
