#pragma once

#include "glChoicePopup.hpp"
#include "glColor.hpp"
#include "glPlayer.hpp"
#include "glPopupWindow.hpp"
#include "glShaderProgram.hpp"
#include "glTextService.hpp"
#include "glTexture.hpp"
#include "inputDevicesState.hpp"
#include "inventory.hpp"
#include "itemStore.hpp"
#include "menuSounds.hpp"
#include "point.hpp"
#include "size.hpp"
#include "texture.hpp"
#include <GL/glew.h>
#include <SDL2/SDL_events.h>
#include <SDL2/SDL_mixer.h>
#include <boost/optional.hpp>
#include <map>
#include <memory>
#include <string>

namespace thewarrior::ui {

enum InventoryInputMode {
    List,
    ItemPopup,
    StatsItemPopup,
    WeaponOrArmorPopup,
    MoveItem,
    DropItemPopup,
};

class GLInventory : public GLPopupWindow {
  public:
    GLInventory();
    ~GLInventory() override = default;
    void
    initialize(const std::string &resourcePath,
               std::shared_ptr<GLPlayer> glPlayer,
               std::shared_ptr<GLTextService> textService,
               std::shared_ptr<thewarrior::models::ItemStore> itemStore,
               const std::map<std::string, unsigned int> *texturesGLItemStore,
               std::shared_ptr<InputDevicesState> inputDevicesState);
    void setInventory(std::shared_ptr<thewarrior::models::Inventory> inventory);
    void setBattleMode(bool enabled);
    bool isBattleMode() const;
    boost::signals2::signal<void(size_t)> m_battleItemSelected;
    void update();
    void generateGLInventory();
    void render();
    void gameWindowSizeChanged(const thewarrior::models::Size<> &size);

  private:
    std::shared_ptr<thewarrior::models::Inventory> m_inventory = nullptr;
    std::shared_ptr<GLPlayer> m_glPlayer = nullptr;
    std::shared_ptr<Mix_Chunk> m_restoreHealthSound;
    std::shared_ptr<Mix_Chunk> m_itemMovedSound;
    std::shared_ptr<Mix_Chunk> m_itemDropSound;
    std::shared_ptr<Mix_Chunk> m_equipArmorSound;
    std::shared_ptr<Mix_Chunk> m_equipWeaponSound;
    MenuSounds m_menuSounds;
    bool m_battleMode = false;
    bool canUseInBattle(const thewarrior::models::Item &item) const;
    size_t m_inventoryCursorPosition = 0;
    InventoryInputMode m_inputMode = InventoryInputMode::List;
    size_t m_inventoryMoveSrc = 0;
    std::shared_ptr<thewarrior::models::ItemStore> m_itemStore;
    const std::map<std::string, unsigned int> *m_texturesGLItemStore;
    GLuint m_glDetailsIconTextureId;
    thewarrior::models::Point<float> m_detailsBoxPosition = {1.0F, 1.0F};
    GLTexture m_slotsGLTexture = {
        .texture = thewarrior::models::Texture(thewarrior::models::TextureInfo{
            .name = "emptySlot",
            .filename = "item_slot.png",
            .width = 768,
            .height = 256,
            .tileWidth = 256,
            .tileHeight = 256,
        }),
        .glTextureId = 0,
    };
    GLTexture m_inventoryIconsGLTexture = {
        .texture = thewarrior::models::Texture(
            thewarrior::models::TextureInfo{.name = "inventory",
                                            .filename = "inventory.png",
                                            .width = 128,
                                            .height = 32,
                                            .tileWidth = 32,
                                            .tileHeight = 32,}),
        .glTextureId = 0,};
    thewarrior::ui::GLChoicePopup m_choicePopup;
    std::shared_ptr<InputDevicesState> m_inputDevicesState = nullptr;
    Uint64 lastMoveUpTicks = 0;
    Uint64 lastMoveDownTicks = 0;
    Uint64 lastMoveLeftTicks = 0;
    Uint64 lastMoveRightTicks = 0;
    void generateSlots();
    void generateItemIcon(const thewarrior::models::Item &item,
                          thewarrior::models::Point<float> position, float size);
    void generateDetailsInfo();
    void
    generateWeaponDetails(std::shared_ptr<const thewarrior::models::Item> item,
                          float yPosition);
    void
    generateArmorDetails(std::shared_ptr<const thewarrior::models::Item> item,
                         float yPosition);
    void generateStatsItemDetails(
        std::shared_ptr<const thewarrior::models::Item> item, float yPosition);
    void generateDetailLabel(const std::string &text, float xOffsetFromCenter,
                             float yPosition, float scale,
                             GLColor color = GLColor::White);
    void generateTwoColumnsLabels(const std::string &label,
                                  const std::string &value, float yPosition,
                                  float scale,
                                  GLColor colorLabel = GLColor::White,
                                  GLColor colorValue = GLColor::White);
    void generateDetailLabelXCentered(const std::string &text, float yPosition,
                                      float scale,
                                      GLColor color = GLColor::White);
    thewarrior::models::Point<float>
    getRowAndColFromInventoryIndex(size_t index) const;
    void changeMode(InventoryInputMode mode);
    void updateListMode();
    void updateMoveMode();
    void updateInventoryMoveKeys();
    void inventoryMoveUpPressed();
    void inventoryMoveDownPressed();
    void inventoryMoveLeftPressed();
    void inventoryMoveRightPressed();
    void inventoryActionButtonPressed();
    void itemActionPopupClicked(size_t choice);
    void itemActionPopupCanceled();
    void completeMoveActionButtonPressed();
    void prepareMoveItemMode();
    void prepareDropItemPopup();
    void equipCurrentElement();
    void applyCurrentStatsItem();
    boost::optional<std::string> getSecondaryHandEquipId(
        const thewarrior::models::PlayerEquipment &equipment) const;
    boost::optional<std::string> getArmorItemEquipId(
        const boost::optional<thewarrior::models::ArmorItem> &armor) const;
    void completeEquipTransaction(
        const boost::optional<std::string> &currentEquipedId);
};

} // namespace thewarrior::ui
