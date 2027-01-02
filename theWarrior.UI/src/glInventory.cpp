#include <fmt/format.h>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include "glInventory.hpp"
#include "armorItem.hpp"
#include "menuSounds.hpp"
#include "point.hpp"
#include "statsItem.hpp"
#include "weaponItem.hpp"

using namespace thewarrior::models;

namespace thewarrior::ui {

const size_t COL_MAX = 7;
namespace {

constexpr float slotSize = 68;
constexpr float slotPitch = 78;

template<typename EquipmentItem>
std::shared_ptr<const Item> copyEquippedItem(const boost::optional<EquipmentItem> &item) {
    return item ? std::make_shared<EquipmentItem>(*item) : nullptr;
}

std::shared_ptr<const Item> copyEquippedItem(const VariantEquipment &item) {
    if (!item) {
        return nullptr;
    }
    return boost::apply_visitor([](const auto &equipped) -> std::shared_ptr<const Item> {
        return std::make_shared<std::decay_t<decltype(equipped)>>(equipped);
    }, *item);
}

}  // namespace

GLInventory::GLInventory() {
    m_choicePopup.m_choiceClicked.connect(boost::bind(&GLInventory::itemActionPopupClicked, this, boost::placeholders::_1));
    m_choicePopup.m_cancelClicked.connect(boost::bind(&GLInventory::itemActionPopupCanceled, this));
}

GLInventory::~GLInventory() {
    if (m_inventoryIconsGLTexture.glTextureId) {
        m_textureService.unloadTexture(m_inventoryIconsGLTexture.glTextureId);
    }
}

void GLInventory::initialize(const std::string &resourcePath,
                             std::shared_ptr<GLPlayer> glPlayer,
                             std::shared_ptr<GLTextService> textService,
                             std::shared_ptr<ItemStore> itemStore,
                             const std::map<std::string, unsigned int> *texturesGLItemStore,
                             std::shared_ptr<InputDevicesState> inputDevicesState,
                             std::shared_ptr<MenuSounds> menuSounds) {
    initializeSheet(resourcePath, textService);
    m_glPlayer = glPlayer;
    m_textureService.loadTexture(m_inventoryIconsGLTexture);
    m_itemStore = itemStore;
    m_texturesGLItemStore = texturesGLItemStore;
    m_inputDevicesState = inputDevicesState;
    m_menuSounds = menuSounds;
    m_choicePopup.initializeInput(inputDevicesState, m_menuSounds);
    m_restoreHealthSound = std::shared_ptr<Mix_Chunk>(
        Mix_LoadWAV(fmt::format("{0}/sounds/restoreHealth.wav", resourcePath).c_str()),
        Mix_FreeChunk);
    if (m_restoreHealthSound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
    m_itemMovedSound = std::shared_ptr<Mix_Chunk>(
        Mix_LoadWAV(fmt::format("{0}/sounds/item_moved.wav", resourcePath).c_str()),
        Mix_FreeChunk);
    if (m_itemMovedSound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
    m_itemDropSound = std::shared_ptr<Mix_Chunk>(
        Mix_LoadWAV(fmt::format("{0}/sounds/item_drop.wav", resourcePath).c_str()),
        Mix_FreeChunk);
    if (m_itemDropSound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
    m_equipArmorSound = std::shared_ptr<Mix_Chunk>(
        Mix_LoadWAV(fmt::format("{0}/sounds/equip_armor.wav", resourcePath).c_str()),
        Mix_FreeChunk);
    if (m_equipArmorSound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
    m_equipWeaponSound = std::shared_ptr<Mix_Chunk>(
        Mix_LoadWAV(fmt::format("{0}/sounds/equip_weapon.wav", resourcePath).c_str()),
        Mix_FreeChunk);
    if (m_equipWeaponSound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
}

void GLInventory::setInventory(std::shared_ptr<Inventory> inventory) {
    m_inventory = inventory;
}

void GLInventory::setBattleMode(bool enabled) {
    m_battleMode = enabled;
    m_inputMode = InventoryInputMode::List;
    m_inputDevicesState->reset();
}

bool GLInventory::isBattleMode() const {
    return m_battleMode;
}

bool GLInventory::canUseInBattle(const Item &item) const {
    const auto *statsItem = dynamic_cast<const StatsItem*>(&item);
    return statsItem != nullptr && statsItem->getStatChanging() == Stats::Vitality;
}

void GLInventory::generateGLInventory() {
    beginSheet("INVENTORY");
    generateDetailsInfo();
    const bool moving = m_inputMode == MoveItem;
    rectangle(336, 77, 536, 45, Gold);
    label(moving ? "Choose destination" : "Backpack", 351, 107, 350, 0.43F, Brown);
    label(fmt::format("{} / {}", m_inventory->getItemCount(), m_inventory->getSlotCount()),
          710, 106, 147, 0.36F, Brown, 1);
    generateSlots();
    if (m_inputMode != List && !moving) {
        generateActionMenu();
    }
    generateFooter();
}

void GLInventory::generateItemIcon(const Item &item, Point<float> position, float size) {
    const Texture *texture = &m_inventoryIconsGLTexture.texture;
    int index = 0;
    GLuint id = m_inventoryIconsGLTexture.glTextureId;
    const auto stored = m_itemStore->getTextureContainer().getTextureByName(item.getTextureName());
    const auto loaded = m_texturesGLItemStore->find(item.getTextureName());
    if (stored && loaded != m_texturesGLItemStore->end()) {
        texture = &stored->get();
        index = item.getTextureIndex();
        id = loaded->second;
    }
    generateQuad(m_glObjects, {position.x() * m_scale, position.y() * m_scale},
                 {size * m_scale, size * m_scale}, texture, index, id);
    m_glObjects.back().grayedOut = m_battleMode && !canUseInBattle(item);
}

void GLInventory::generateSlots() {
    const bool moving = m_inputMode == MoveItem;
    for (size_t index = 0; index < m_inventory->getSlotCount(); ++index) {
        const float x = 336 + slotPitch * static_cast<float>(index % COL_MAX);
        const float y = 139 + slotPitch * static_cast<float>(index / COL_MAX);
        const bool selected = index == m_inventoryCursorPosition;
        const bool source = moving && index == m_inventoryMoveSrc;
        const float inset = selected || source ? 3.0F : 1.0F;
        rectangle(x, y, slotSize, slotSize, selected ? Gold : source ? Health : Divider);
        rectangle(x + inset, y + inset, slotSize - 2 * inset, slotSize - 2 * inset, selected ? Highlight : Ink);
        if (const auto item = m_inventory->getItem(index)) {
            generateItemIcon(*item, {x + 10, y + 10}, 48);
        }
    }
    const auto item = m_inventory->getItem(m_inventoryCursorPosition);
    std::string status = fmt::format("Slot {}", m_inventoryCursorPosition + 1);
    if (moving) {
        if (m_inventoryCursorPosition == m_inventoryMoveSrc) {
            status = "Select another slot to move or swap.";
        } else {
            status = item ? "Swap with " + item->getName() : "Move to " + status;
        }
    } else if (m_battleMode && item && !canUseInBattle(*item)) {
        status = "Unavailable in battle";
    }
    label(status, 336, 555, 536, 0.33F, LightGray, 0.5F);
}

void GLInventory::generateDetailsInfo() {
    rectangle(28, 77, 285, 492, Ink);
    const auto stats = m_glPlayer->getStats();
    rectangle(44, 426, 253, 1, Divider);
    const auto stat = [&](int icon, float y, const std::string &name, const std::string &value) {
        generateQuad(m_glObjects, {44 * m_scale, (y - 22) * m_scale}, {26 * m_scale, 26 * m_scale},
                     &m_inventoryIconsGLTexture.texture, icon, m_inventoryIconsGLTexture.glTextureId);
        label(name, 80, y, 94, 0.32F, LightGray);
        label(value, 174, y, 123, 0.33F, White, 1);
    };
    stat(1, 465, "HP", fmt::format("{} / {}", stats.health, stats.maxHealth));
    stat(2, 505, "Attack", fmt::format("{}", stats.attack));
    stat(3, 545, "Defense", fmt::format("{}", stats.defense));

    const auto item = m_inventory->getItem(m_inputMode == MoveItem ? m_inventoryMoveSrc : m_inventoryCursorPosition);
    if (!item) {
        generateDetailLabelXCentered("Empty slot", 235, 0.43F);
        generateDetailLabelXCentered(m_battleMode ? "Select a healing item." : "Select an item to inspect it.",
                                     270, 0.31F, LightGray);
        return;
    }

    generateItemIcon(*item, {130, 94}, 80);
    generateDetailLabelXCentered(item->getName(), 204, 0.41F);
    auto description = item->getOptionalDescription();
    for (char &ch : description) {
        if (ch < 0) {
            ch = ' ';
        }
    }
    auto lines = m_textService->prepareTextForDisplay({313, 100}, description, 0.31F).lines;
    if (lines.size() > 4) {
        lines.resize(4);
        lines.back() += "...";
    }
    float y = 236;
    for (const auto &line : lines) {
        generateDetailLabelXCentered(line, y, 0.31F, LightGray);
        y += 21;
    }
    switch (item->getType()) {
    case ItemType::Armor:
        generateArmorDetails(item, 343);
        break;
    case ItemType::Weapon:
        generateWeaponDetails(item, 343);
        break;
    case ItemType::StatsItem:
        generateStatsItemDetails(item, 343);
        break;
    default:
        break;
    }
}

void GLInventory::generateActionMenu() {
    const auto &choices = m_choicePopup.choices();
    const float height = 118 + 50 * static_cast<float>(choices.size());
    const float top = 329 - height / 2;
    rectangle(413, top + 7, 396, height, Ink);
    rectangle(406, top, 396, height, Gold);
    rectangle(409, top + 3, 390, height - 6, Navy);
    const bool dropping = m_inputMode == DropItemPopup;
    label(dropping ? "Drop this item?" : "Item actions", 420, top + 36, 368, 0.43F, White, 0.5F);
    const auto item = m_inventory->getItem(m_inventoryCursorPosition);
    label(item->getName(), 420, top + 67, 368, 0.34F, LightGray, 0.5F);
    float y = top + 88;
    for (size_t index = 0; index < choices.size(); ++index) {
        choiceRow(choices[index], 426, y, 356, index == m_choicePopup.selectedIndex());
        y += 50;
    }
}

void GLInventory::generateFooter() {
    rectangle(28, 585, 844, 1, Divider);
    const bool moving = m_inputMode == MoveItem;
    const bool popup = !moving && m_inputMode != List;
    const auto item = m_inventory->getItem(m_inventoryCursorPosition);
    const bool enabled = moving || (item && (!m_battleMode || canUseInBattle(*item)));
    const char *action = popup ? "Confirm" : "Actions";
    if (moving) {
        action = item && m_inventoryMoveSrc != m_inventoryCursorPosition ? "Swap" : "Place";
    }
    label(popup ? "Up / Down   Choose" : "Arrows / D-pad   Select", 32, 615, 275, 0.32F);
    label(fmt::format("Enter / A   {}", action), 310, 615, 280, 0.32F, enabled ? White : Gray, 0.5F);
    label(m_inputMode == List ? "Esc / B   Back" : "Esc / B   Cancel", 600, 615, 268, 0.32F, White, 1);
}

void GLInventory::generateWeaponDetails(std::shared_ptr<const Item> item, float yPosition) {
    const auto *weapon = dynamic_cast<const WeaponItem*>(item.get());
    if (weapon != nullptr) {
        const auto &equipment = m_glPlayer->getEquipment();
        bool showDefenseLossSection = false;
        float defenseLoss = 0.0F;
        auto currentAttackGain = [weapon, equipment]() {
            if (weapon->getSlotInBodyPart() == WeaponBodyPart::MainHand) {
                auto currentWeapon = equipment.getMainHand();
                if (currentWeapon.has_value()) {
                    return currentWeapon->getAttackGain();
                }
            } else if (weapon->getSlotInBodyPart() == WeaponBodyPart::SecondaryHand &&
                     equipment.getSecondaryHandType() == SecondaryHandType::Weapon) {
                auto currentWeapon = equipment.getSecondaryHand();
                return boost::get<WeaponItem>(currentWeapon.get()).getAttackGain();
            }
            return 0.0F;
        }();
        if (weapon->getSlotInBodyPart() == WeaponBodyPart::SecondaryHand &&
            equipment.getSecondaryHandType() == SecondaryHandType::Armor) {
            showDefenseLossSection = true;
            auto currentArmor = equipment.getSecondaryHand();
            defenseLoss = boost::get<ArmorItem>(currentArmor.get()).getDefenseGain() * -1.0F;
        }

        auto gainDifference = weapon->getAttackGain() - currentAttackGain;
        std::string attackGainSymbol = gainDifference >=0 ? "+": "";
        std::string attackValueStr = fmt::format("{0}{1}", attackGainSymbol, gainDifference);
        GLColor valueColor = [gainDifference]() {
            if (gainDifference > 0) return GLColor::Green;
            if (gainDifference < 0) return GLColor::Red;
            return GLColor::White;
        }();
        generateTwoColumnsLabels("Attack: ", attackValueStr, yPosition, 0.33F,
                                 GLColor::White, valueColor);
        float nextSectionY = 25.0F;
        if (showDefenseLossSection) {
            generateTwoColumnsLabels("Defense: ", fmt::format("{0}", defenseLoss), yPosition + nextSectionY, 0.33F,
                                     GLColor::White, GLColor::Red);
            nextSectionY += 25.0F;
        }
        generateTwoColumnsLabels("Slot in: ", WeaponItem::getBodyPartAsString(weapon->getSlotInBodyPart()), yPosition + nextSectionY, 0.33F);
    }
}

void GLInventory::generateArmorDetails(std::shared_ptr<const Item> item, float yPosition) {
    const auto *armor = dynamic_cast<const ArmorItem*>(item.get());
    if (armor != nullptr) {
        const auto &equipment = m_glPlayer->getEquipment();
        bool showAttackLossSection = false;
        float attackLoss = 0.0F;
        auto currentDefenseGain = [armor, equipment]() {
            switch (armor->getSlotInBodyPart()) {
            case ArmorBodyPart::SecondaryHand:
                return equipment.getSecondaryHandType() != SecondaryHandType::Armor ?
                      0.0F :
                      boost::get<ArmorItem>(equipment.getSecondaryHand().get()).getDefenseGain();
            case ArmorBodyPart::Head:
                return equipment.getHead().has_value() ? equipment.getHead()->getDefenseGain() : 0.0F;
            case ArmorBodyPart::UpperBody:
                return equipment.getUpperBody().has_value() ? equipment.getUpperBody()->getDefenseGain() : 0.0F;
            case ArmorBodyPart::LowerBody:
                return equipment.getLowerBody().has_value() ? equipment.getLowerBody()->getDefenseGain() : 0.0F;
            case ArmorBodyPart::Hands:
                return equipment.getHands().has_value() ? equipment.getHands()->getDefenseGain() : 0.0F;
            case ArmorBodyPart::Feet:
                return equipment.getFeet().has_value() ? equipment.getFeet()->getDefenseGain() : 0.0F;
            default:
                return 0.0F;
            }
        }();
        if (armor->getSlotInBodyPart() == ArmorBodyPart::SecondaryHand &&
            equipment.getSecondaryHandType() == SecondaryHandType::Weapon) {
            showAttackLossSection = true;
            auto currentWeapon = equipment.getSecondaryHand();
            attackLoss = boost::get<WeaponItem>(currentWeapon.get()).getAttackGain() * -1.0F;
        }
        auto gainDifference = armor->getDefenseGain() - currentDefenseGain;
        std::string defenseGainSymbol = gainDifference >=0 ? "+": "";
        std::string defenseValueStr = fmt::format("{0}{1}", defenseGainSymbol, gainDifference);
        GLColor valueColor = [gainDifference]() {
            if (gainDifference > 0) return GLColor::Green;
            if (gainDifference < 0) return GLColor::Red;
            return GLColor::White;
        }();
        generateTwoColumnsLabels("Defense: ", defenseValueStr, yPosition, 0.33F,
                                 GLColor::White, valueColor);
        float nextSectionY = 25.0F;
        if (showAttackLossSection) {
            generateTwoColumnsLabels("Attack: ", fmt::format("{0}", attackLoss), yPosition + nextSectionY, 0.33F,
                                     GLColor::White, GLColor::Red);
            nextSectionY += 25.0F;
        }
        generateTwoColumnsLabels("Slot in: ", ArmorItem::getBodyPartAsString(armor->getSlotInBodyPart()), yPosition + nextSectionY, 0.33F);
    }
}

void GLInventory::generateStatsItemDetails(std::shared_ptr<const Item> item, float yPosition) {
    const auto *statsItem = dynamic_cast<const StatsItem *>(item.get());
    if (statsItem && statsItem->getStatChanging() == Stats::Vitality) {
        generateTwoColumnsLabels("HP", fmt::format("{:+}", static_cast<int>(statsItem->getGain())), yPosition, 0.35F);
        yPosition += 25;
    }
    if (statsItem != nullptr && statsItem->getLimitOfOneApplied()) {
        generateDetailLabelXCentered("Limit of one applied.", yPosition, 0.32F, GLColor::LightGray);
    }
    if (statsItem != nullptr && statsItem->getDurationInTurn() > 0) {
        generateDetailLabelXCentered(fmt::format("Last {0} seconds.", statsItem->getDurationInTurn()),
                            yPosition + 25.0F,
                            0.32F, GLColor::LightGray);
    }
}
void GLInventory::generateDetailLabelXCentered(const std::string &text, float yPosition,
                                               float scale, GLColor color) {
    label(text, 44, yPosition, 253, scale, color, 0.5F);
}

void GLInventory::generateTwoColumnsLabels(const std::string &name, const std::string &value,
                                           float yPosition, float scale, GLColor colorLabel, GLColor colorValue) {
    label(name, 44, yPosition, 96, scale, colorLabel);
    label(value, 140, yPosition, 157, scale, colorValue, 1);
}

void GLInventory::gameWindowSizeChanged(const Size<> &size) {
    if (resizeSheet(size)) {
        generateGLInventory();
    }
}

void GLInventory::changeMode(InventoryInputMode mode) {
    m_inputMode = mode;
    generateGLInventory();
}

void GLInventory::update() {
    switch (m_inputMode) {
        case InventoryInputMode::List:
            updateListMode();
            break;
        case InventoryInputMode::MoveItem:
            updateMoveMode();
            break;
        case InventoryInputMode::ItemPopup:
        case InventoryInputMode::StatsItemPopup:
        case InventoryInputMode::WeaponOrArmorPopup:
        case InventoryInputMode::DropItemPopup: {
            const auto previous = m_choicePopup.selectedIndex();
            m_choicePopup.update();
            if (previous != m_choicePopup.selectedIndex()) {
                generateGLInventory();
            }
            break;
        }
    }
}

void GLInventory::updateListMode() {
    updateInventoryMoveKeys();
    if (m_inputDevicesState->getButtonAState() == InputElementState::Released) {
        inventoryActionButtonPressed();
    } else if (m_inputDevicesState->getButtonBState() == InputElementState::Released) {
        m_menuSounds->playBack();
        onCloseEvent();
    }
}

void GLInventory::updateMoveMode() {
    updateInventoryMoveKeys();
    if (m_inputDevicesState->getButtonAState() == InputElementState::Released) {
        completeMoveActionButtonPressed();
    } else if (m_inputDevicesState->getButtonBState() == InputElementState::Released) {
        m_menuSounds->playBack();
        changeMode(InventoryInputMode::List);
    }
}

void GLInventory::updateInventoryMoveKeys() {
    const Uint64 MS_BETWEEN_SELECTION_CHANGE = 110;
    auto inputUpTicks = m_inputDevicesState->getUpPressedTicks();

    if (m_inputDevicesState->getUpPressed() &&
        inputUpTicks.has_value() &&
        (inputUpTicks.value() - lastMoveUpTicks) > MS_BETWEEN_SELECTION_CHANGE) {
        inventoryMoveUpPressed();
        lastMoveUpTicks = inputUpTicks.value();
        return;
    } 
    if (!m_inputDevicesState->getUpPressed()) {
        lastMoveUpTicks = 0;
    }


    auto inputDownTicks = m_inputDevicesState->getDownPressedTicks();
    if (m_inputDevicesState->getDownPressed() &&
        inputDownTicks.has_value() &&
        (inputDownTicks.value() - lastMoveDownTicks) > MS_BETWEEN_SELECTION_CHANGE) {
        inventoryMoveDownPressed();
        lastMoveDownTicks = inputDownTicks.value();
        return;
    } 
    if (!m_inputDevicesState->getDownPressed()) {
        lastMoveDownTicks = 0;
    }

    auto inputLeftTicks = m_inputDevicesState->getLeftPressedTicks();
    if (m_inputDevicesState->getLeftPressed() &&
        inputLeftTicks.has_value() &&
        (inputLeftTicks.value() - lastMoveLeftTicks) > MS_BETWEEN_SELECTION_CHANGE) {
        inventoryMoveLeftPressed();
        lastMoveLeftTicks = inputLeftTicks.value();
        return;
    } 
    if (!m_inputDevicesState->getLeftPressed()) {
        lastMoveLeftTicks = 0;
    }

    auto inputRightTicks = m_inputDevicesState->getRightPressedTicks();
    if (m_inputDevicesState->getRightPressed() &&
        inputRightTicks.has_value() &&
        (inputRightTicks.value() - lastMoveRightTicks) > MS_BETWEEN_SELECTION_CHANGE) {
        inventoryMoveRightPressed();
        lastMoveRightTicks = inputRightTicks.value();
        return;
    } 
    if (!m_inputDevicesState->getRightPressed()) {
        lastMoveRightTicks = 0;
    }
}

void GLInventory::inventoryMoveUpPressed() {
    if (m_inventoryCursorPosition >= COL_MAX) {
        m_inventoryCursorPosition -= COL_MAX;
        m_menuSounds->playMove();
        generateGLInventory();
    }
}

void GLInventory::inventoryMoveDownPressed() {
    if (m_inventoryCursorPosition + COL_MAX < INVENTORY_MAX) {
        m_inventoryCursorPosition += COL_MAX;
        m_menuSounds->playMove();
        generateGLInventory();
    }
}

void GLInventory::inventoryMoveLeftPressed() {
    if (m_inventoryCursorPosition > 0) {
        m_inventoryCursorPosition--;
        m_menuSounds->playMove();
        generateGLInventory();
    }
}

void GLInventory::inventoryMoveRightPressed() {
    if (m_inventoryCursorPosition + 1 != INVENTORY_MAX) {
        m_inventoryCursorPosition++;
        m_menuSounds->playMove();
        generateGLInventory();
    }
}

void GLInventory::inventoryActionButtonPressed() {
    switch (m_inputMode) {
    case InventoryInputMode::List: {
        // Check if the cell contains an Item
        auto item = m_inventory->getItem(m_inventoryCursorPosition);
        if (m_battleMode) {
            if (item && canUseInBattle(*item)) {
                m_menuSounds->playClick();
                m_choicePopup.prepareChoices({"Use"});
                changeMode(InventoryInputMode::StatsItemPopup);
            }
            break;
        }
        if (item) {
            m_menuSounds->playClick();
            if (item->getType() == ItemType::StatsItem) {
                m_choicePopup.prepareChoices({"Use", "Move", "Drop"});
                changeMode(InventoryInputMode::StatsItemPopup);
            } else if (item->getType() == ItemType::Armor ||
                       item->getType() == ItemType::Weapon) {
                m_choicePopup.prepareChoices({"Equip", "Move", "Drop"});
                changeMode(InventoryInputMode::WeaponOrArmorPopup);
            } else if (item->getType() == ItemType::Item) {
                m_choicePopup.prepareChoices({"Move", "Drop"});
                changeMode(InventoryInputMode::ItemPopup);
            }
        }
    } break;
    default:
        break;
    }
}

void GLInventory::itemActionPopupClicked(size_t choice) {
    if (m_battleMode) {
        auto item = m_inventory->getItem(m_inventoryCursorPosition);
        if (m_inputMode == InventoryInputMode::StatsItemPopup && choice == 0 &&
            item && canUseInBattle(*item)) {
            m_inputMode = InventoryInputMode::List;
            m_battleItemSelected(m_inventoryCursorPosition);
        }
        return;
    }
    switch (m_inputMode) {
    case InventoryInputMode::StatsItemPopup:
        if (choice == 0) {
            applyCurrentStatsItem();
            m_inventory->dropItem(m_inventoryCursorPosition);
            changeMode(InventoryInputMode::List);
        }
        if (choice == 1) {
            prepareMoveItemMode();
        } else if (choice == 2) {
            prepareDropItemPopup();
        }
        break;
    case InventoryInputMode::ItemPopup:
        if (choice == 0) {
            prepareMoveItemMode();
        } else if (choice == 1) {
            prepareDropItemPopup();
        }
        break;
    case InventoryInputMode::WeaponOrArmorPopup:
        if (choice == 0) {
            equipCurrentElement();
        } else if (choice == 1) {
            prepareMoveItemMode();
        } else if (choice == 2) {
            prepareDropItemPopup();
        }
        break;
    case InventoryInputMode::DropItemPopup :
        if (choice == 0) {
            changeMode(InventoryInputMode::List);
        } else if (choice == 1) {
            m_inventory->dropItem(m_inventoryCursorPosition);
            if (m_itemDropSound != nullptr) {
                Mix_PlayChannel(-1, m_itemDropSound.get(), 0);
            }
            changeMode(InventoryInputMode::List);
        }
        break;
    default:
        break;
    }
}

void GLInventory::itemActionPopupCanceled() {
    changeMode(InventoryInputMode::List);
}

void GLInventory::completeMoveActionButtonPressed() {
    if (m_itemMovedSound != nullptr) {
        Mix_PlayChannel(-1, m_itemMovedSound.get(), 0);
    }
    m_inventory->moveItem(m_inventoryMoveSrc, m_inventoryCursorPosition);
    changeMode(InventoryInputMode::List);
}

void GLInventory::prepareMoveItemMode() {
    m_inventoryMoveSrc = m_inventoryCursorPosition;
    changeMode(InventoryInputMode::MoveItem);
}

void GLInventory::prepareDropItemPopup() {
    m_choicePopup.prepareChoices({"Keep", "Drop"});
    m_choicePopup.setBackChoice(0);
    changeMode(InventoryInputMode::DropItemPopup);
}

void GLInventory::equipCurrentElement() {
    const auto item = m_inventory->getItem(m_inventoryCursorPosition);
    if (!item) {
        return;
    }

    // Prepare the equipment change before modifying the inventory.
    auto equipment = m_glPlayer->getEquipment();
    std::shared_ptr<const Item> oldItem;
    Mix_Chunk *equipSound = nullptr;
    if (const auto *weapon = dynamic_cast<const WeaponItem *>(item.get())) {
        switch (weapon->getSlotInBodyPart()) {
        case WeaponBodyPart::MainHand:
            oldItem = copyEquippedItem(equipment.getMainHand());
            equipment.setMainHand(*weapon);
            break;
        case WeaponBodyPart::SecondaryHand:
            oldItem = copyEquippedItem(equipment.getSecondaryHand());
            equipment.setSecondaryHand(VariantEquipment(*weapon));
            break;
        default:
            return;
        }
        equipSound = m_equipWeaponSound.get();
    } else if (const auto *armor = dynamic_cast<const ArmorItem *>(item.get())) {
        switch (armor->getSlotInBodyPart()) {
        case ArmorBodyPart::Head:
            oldItem = copyEquippedItem(equipment.getHead());
            equipment.setHead(*armor);
            break;
        case ArmorBodyPart::UpperBody:
            oldItem = copyEquippedItem(equipment.getUpperBody());
            equipment.setUpperBody(*armor);
            break;
        case ArmorBodyPart::LowerBody:
            oldItem = copyEquippedItem(equipment.getLowerBody());
            equipment.setLowerBody(*armor);
            break;
        case ArmorBodyPart::Hands:
            oldItem = copyEquippedItem(equipment.getHands());
            equipment.setHands(*armor);
            break;
        case ArmorBodyPart::Feet:
            oldItem = copyEquippedItem(equipment.getFeet());
            equipment.setFeet(*armor);
            break;
        case ArmorBodyPart::SecondaryHand:
            oldItem = copyEquippedItem(equipment.getSecondaryHand());
            equipment.setSecondaryHand(VariantEquipment(*armor));
            break;
        default:
            return;
        }
        equipSound = m_equipArmorSound.get();
    } else {
        return;
    }

    if (completeEquipTransaction(std::move(equipment), oldItem) && equipSound != nullptr) {
        Mix_PlayChannel(-1, equipSound, 0);
    }
}

void GLInventory::applyCurrentStatsItem() {
    auto item = m_inventory->getItem(m_inventoryCursorPosition);
    if (item != nullptr && item->getType() == ItemType::StatsItem) {
        const auto *statsItem = dynamic_cast<const StatsItem*>(item.get());
        if (statsItem != nullptr && statsItem->getStatChanging() == Stats::Vitality) {
            if (m_restoreHealthSound != nullptr) {
                Mix_PlayChannel(-1, m_restoreHealthSound.get(), 0);
            }
            m_glPlayer->restoreHealth(static_cast<int>(statsItem->getGain()));
        }
    }
}

bool GLInventory::completeEquipTransaction(PlayerEquipment &&equipment,
                                           const std::shared_ptr<const Item> &oldItem) {
    const bool inventoryUpdated = oldItem
        ? m_inventory->replaceItem(m_inventoryCursorPosition, oldItem)
        : m_inventory->dropItem(m_inventoryCursorPosition);
    if (inventoryUpdated) {
        m_glPlayer->getEquipment() = std::move(equipment);
    }
    changeMode(InventoryInputMode::List);
    return inventoryUpdated;
}

}  // namespace thewarrior::ui
