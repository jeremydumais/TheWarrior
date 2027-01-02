#pragma once

#include <SDL2/SDL_events.h>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "glPlayer.hpp"
#include "glPopupWindow.hpp"
#include "glTextService.hpp"
#include "glTexture.hpp"
#include "inputDevicesState.hpp"
#include "itemStore.hpp"
#include "menuSounds.hpp"
#include "point.hpp"
#include "spellStore.hpp"

namespace thewarrior::ui {

class GLCharacterWindow : public GLSheetWindow {
 public:
    GLCharacterWindow();
    ~GLCharacterWindow() override;
    void initialize(const std::string &resourcePath,
                    std::shared_ptr<GLPlayer> glPlayer,
                    std::shared_ptr<GLTextService> textService,
                    std::shared_ptr<thewarrior::models::ItemStore> itemStore,
                    const std::map<std::string, unsigned int> *texturesGLItemStore,
                    const std::map<std::string, std::shared_ptr<Mix_Chunk>> &spellSounds,
                    std::shared_ptr<InputDevicesState> inputDevicesState,
                    const std::shared_ptr<MenuSounds> &menuSounds);
    void update();
    void open(const thewarrior::models::SpellStore &spellStore);
    void generateGLElements();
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
    std::shared_ptr<MenuSounds> m_menuSounds;
    std::map<std::string, std::shared_ptr<Mix_Chunk>> m_spellSounds;
    GLTexture m_landscape{thewarrior::models::Texture({"battleLandscape", "battle_landscape.png",
                                                     1536, 512, 512, 512}), 0};
    int m_selectedSlot = 0;
    std::vector<std::shared_ptr<const thewarrior::models::Spell>> m_learnedSpells;
    size_t m_selectedSpell = 0;
    std::string m_spellOutcome;
    int m_previousDirection = 0;
    int m_previousHorizontal = 0;
    bool m_showSpells = false;
    bool m_showUnequipNotice = false;
    void addSummary();
    void addEquipment();
    void addSpells();
    std::string spellBlockedReason(const thewarrior::models::Spell &spell) const;
    void castSelectedSpell();
    void addRowBackground(float y, bool selected);
    void addItemToSlot(const thewarrior::models::Item *item, thewarrior::models::Point<float> location);
};

}  // namespace thewarrior::ui
