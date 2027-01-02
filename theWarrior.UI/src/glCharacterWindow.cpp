#include "glCharacterWindow.hpp"
#include <algorithm>
#include <array>
#include <fmt/format.h>

using namespace thewarrior::models;

namespace thewarrior::ui {
namespace {

constexpr std::array slotNames{"Main hand", "Off hand", "Head", "Upper body", "Hands", "Lower body", "Feet"};

const Item *offHand(const PlayerEquipment &equipment) {
    const auto &hand = equipment.getSecondaryHand();
    if (!hand) {
        return nullptr;
    }
    if (const auto *weapon = boost::get<WeaponItem>(&*hand)) {
        return weapon;
    }
    return boost::get<ArmorItem>(&*hand);
}

std::array<const Item *, slotNames.size()> equipmentItems(const PlayerEquipment &gear) {
    return {gear.getMainHand().get_ptr(), offHand(gear), gear.getHead().get_ptr(),
            gear.getUpperBody().get_ptr(), gear.getHands().get_ptr(),
            gear.getLowerBody().get_ptr(), gear.getFeet().get_ptr(),};
}

}  // namespace

GLCharacterWindow::GLCharacterWindow() : GLSheetWindow() {}

GLCharacterWindow::~GLCharacterWindow() {
    if (m_palette.glTextureId) {
        m_textureService.unloadTexture(m_landscape.glTextureId);
        m_textureService.unloadTexture(m_characterWindowIconsGLTexture.glTextureId);
    }
}

void GLCharacterWindow::initialize(const std::string &resourcePath,
                                   std::shared_ptr<GLPlayer> glPlayer,
                                   std::shared_ptr<GLTextService> textService,
                                   std::shared_ptr<ItemStore> itemStore,
                                   const std::map<std::string, unsigned int> *texturesGLItemStore,
                                   const std::map<std::string, std::shared_ptr<Mix_Chunk>> &spellSounds,
                                   std::shared_ptr<InputDevicesState> inputDevicesState,
                                   const std::shared_ptr<MenuSounds> &menuSounds) {
    initializeSheet(resourcePath, textService);
    m_glPlayer = glPlayer;
    m_itemStore = itemStore;
    m_texturesGLItemStore = texturesGLItemStore;
    m_spellSounds = spellSounds;
    m_inputDevicesState = inputDevicesState;
    m_menuSounds = menuSounds;
    m_textureService.loadTexture(m_landscape);
    m_textureService.loadTexture(m_characterWindowIconsGLTexture);
}

void GLCharacterWindow::open(const SpellStore &spellStore) {
    m_learnedSpells = spellStore.getSpellsForLevel(m_glPlayer->getLevel());
    m_selectedSpell = 0;
    m_spellOutcome.clear();
    m_showUnequipNotice = false;
    m_previousDirection = m_inputDevicesState->getDownPressed() - m_inputDevicesState->getUpPressed();
    m_previousHorizontal = m_inputDevicesState->getRightPressed() - m_inputDevicesState->getLeftPressed();
    generateGLElements();
}

void GLCharacterWindow::update() {
    const int horizontal = m_inputDevicesState->getRightPressed() - m_inputDevicesState->getLeftPressed();
    const int direction = m_inputDevicesState->getDownPressed() - m_inputDevicesState->getUpPressed();
    const bool switchSection = horizontal != 0 && horizontal != m_previousHorizontal;
    const bool moveSelection = direction != 0 && direction != m_previousDirection;
    m_previousHorizontal = horizontal;
    m_previousDirection = direction;
    const bool confirm = m_inputDevicesState->getButtonAState() == InputElementState::Released;
    const bool back = m_inputDevicesState->getButtonBState() == InputElementState::Released;
    if (m_showUnequipNotice) {
        if (confirm || back) {
            m_showUnequipNotice = false;
            m_menuSounds->playBack();
            generateGLElements();
        }
        return;
    }
    if (back) {
        m_menuSounds->playBack();
        onCloseEvent();
        return;
    }
    if (switchSection) {
        m_showSpells = !m_showSpells;
        m_spellOutcome.clear();
        m_menuSounds->playMove();
    } else if (m_showSpells) {
        const auto count = m_learnedSpells.size();
        if (moveSelection && count > 1) {
            m_selectedSpell = direction > 0 ? (m_selectedSpell + 1) % count
                                            : (m_selectedSpell + count - 1) % count;
            m_spellOutcome.clear();
            m_menuSounds->playMove();
        } else if (confirm && count > 0) {
            castSelectedSpell();
        } else {
            return;
        }
    } else if (moveSelection) {
        constexpr int count = slotNames.size();
        m_selectedSlot = (m_selectedSlot + direction + count) % count;
        m_menuSounds->playMove();
    } else if (confirm && equipmentItems(m_glPlayer->getEquipment())[static_cast<size_t>(m_selectedSlot)]) {
        m_showUnequipNotice = true;
        m_menuSounds->playClick();
    } else {
        return;
    }
    generateGLElements();
}

void GLCharacterWindow::generateGLElements() {
    beginSheet("CHARACTER");
    addSummary();
    rectangle(336, 77, 264, 45, m_showSpells ? Ink : Gold);
    rectangle(608, 77, 264, 45, m_showSpells ? Gold : Ink);
    label("Equipment", 336, 107, 264, 0.46F, m_showSpells ? LightGray : Brown, 0.5F);
    label("Spells", 608, 107, 264, 0.46F, m_showSpells ? Brown : LightGray, 0.5F);
    rectangle(28, 585, 844, 1, Divider);
    if (!m_showUnequipNotice) {
        label("Left / Right   Section", 32, 615, 211, 0.32F);
        label("Esc / B   Back", 700, 615, 168, 0.32F, White, 1);
    }
    if (m_showSpells) {
        addSpells();
    } else {
        addEquipment();
    }
}

void GLCharacterWindow::addSummary() {
    rectangle(28, 77, 285, 492, Ink);
    generateQuad(m_glObjects, {28 * m_scale, 77 * m_scale}, {285 * m_scale, 142 * m_scale},
                 &m_landscape.texture, 0, m_landscape.glTextureId);
    generateQuad(m_glObjects, {122 * m_scale, 108 * m_scale}, {96 * m_scale, 96 * m_scale},
                 &m_glPlayer->getTexture(), m_glPlayer->getPortraitIndex(), m_glPlayer->getTextureGLId());
    label(m_glPlayer->getName(), 40, 254, 261, 0.56F, White, 0.5F);
    label(fmt::format("Warrior   /   Level {}", m_glPlayer->getLevel()), 40, 281, 261, 0.32F, LightGray, 0.5F);

    const auto stats = m_glPlayer->getStats();
    const auto stat = [&](float y, const std::string &name, const std::string &value) {
        label(name, 46, y, 110, 0.35F, LightGray);
        label(value, 156, y, 139, 0.35F, White, 1);
    };
    const auto statWithBar = [&](float y, const std::string &name, int current, int maximum, PanelColor color) {
        stat(y, name, fmt::format("{} / {}", current, maximum));
        rectangle(46, y + 10, 249, 12, Divider);
        if (current > 0 && maximum > 0) {
            const float fraction = static_cast<float>(std::min(current, maximum)) / static_cast<float>(maximum);
            rectangle(46, y + 10, 249.0F * fraction, 12, color);
        }
    };
    statWithBar(316, "HP", stats.health, stats.maxHealth, Health);
    statWithBar(365, "MP", stats.magicPoint, stats.maxMagicPoint, Magic);
    rectangle(46, 405, 249, 1, Divider);
    stat(437, "Attack", fmt::format("{}", stats.attack));
    stat(472, "Defense", fmt::format("{}", stats.defense));
    stat(507, "Experience", fmt::format("{}", m_glPlayer->getExperience()));
    stat(542, "Gold", fmt::format("{} G", m_glPlayer->getGold()));
}

void GLCharacterWindow::addRowBackground(float y, bool selected) {
    if (selected) {
        rectangle(336, y, 536, 46, Gold);
        rectangle(338, y + 2, 532, 42, Highlight);
        label(">", 343, y + 30, 21, 0.4F);
    } else {
        rectangle(336, y + 45, 536, 1, Divider);
    }
}

std::string GLCharacterWindow::spellBlockedReason(const Spell &spell) const {
    if (spell.getUsageContext() != SpellUsageContext::BattleAndExploration ||
        spell.getEffectType() != SpellEffectType::HealthRestoration) {
        return "Can only be cast in battle.";
    }
    if (m_glPlayer->isDead() || !m_glPlayer->hasLearnedSpell(spell)) {
        return "Cannot cast this spell.";
    }
    if (spell.getMpCost() <= 0 || spell.getMagnitude() <= 0) {
        return "Incomplete spell data.";
    }
    const auto stats = m_glPlayer->getStats();
    if (stats.magicPoint < spell.getMpCost()) {
        return "Not enough MP.";
    }
    if (stats.health >= stats.maxHealth) {
        return "HP is full.";
    }
    return {};
}

void GLCharacterWindow::castSelectedSpell() {
    const auto &spell = *m_learnedSpells[m_selectedSpell];
    m_spellOutcome.clear();
    if (!spellBlockedReason(spell).empty()) {
        m_menuSounds->playClickDisable();
        return;
    }

    const auto stats = m_glPlayer->getStats();
    const int restored = std::min(spell.getMagnitude(), stats.maxHealth - stats.health);
    m_glPlayer->restoreHealth(restored);
    m_glPlayer->reduceMagicPoint(spell.getMpCost());
    m_spellOutcome = fmt::format("Restored {} HP. Spent {} MP.", restored, spell.getMpCost());

    const auto sound = m_spellSounds.find(spell.getId());
    if (sound == m_spellSounds.end() || !sound->second || Mix_PlayChannel(-1, sound->second.get(), 0) < 0) {
        m_menuSounds->playClick();
    }
}

void GLCharacterWindow::addSpells() {
    if (m_learnedSpells.empty()) {
        rectangle(336, 132, 536, 437, Ink);
        label("No spells learned yet.", 352, 358, 504, 0.4F, LightGray, 0.5F);
        return;
    }

    constexpr size_t rows = 6;
    const auto first = (m_selectedSpell / rows) * rows;
    const auto end = std::min(first + rows, m_learnedSpells.size());
    label("Learned spells", 348, 159, 350, 0.35F, LightGray);
    label(fmt::format("{} / {}", m_selectedSpell + 1, m_learnedSpells.size()),
          708, 159, 151, 0.35F, LightGray, 1);
    for (size_t index = first; index < end; ++index) {
        const auto &spell = *m_learnedSpells[index];
        const float y = 172 + 46 * static_cast<float>(index - first);
        addRowBackground(y, index == m_selectedSpell);
        const bool battleOnly = spell.getUsageContext() == SpellUsageContext::BattleOnly;
        const auto rowColor = battleOnly ? LightGray : White;
        label(spell.getName(), 369, y + 29, 223, 0.36F, rowColor);
        label(battleOnly ? "Battle only" : "Battle & field", 600, y + 29, 145, 0.32F, rowColor);
        label(fmt::format("{} MP", spell.getMpCost()), 750, y + 29, 109, 0.35F, rowColor, 1);
    }

    rectangle(336, 459, 536, 110, Ink);
    const auto &selected = *m_learnedSpells[m_selectedSpell];
    auto description = selected.getDescription();
    // Normalize to the game font's printable glyphs before measuring.
    for (char &ch : description) {
        if (ch < 32 || ch > 126) {
            ch = ' ';
        }
    }
    std::vector<std::string> lines{description};
    m_textService->wrapLinesFromMaxScreenWidth(lines, 504, 0.35F);
    for (size_t i = 0; i < lines.size() && i < 3; ++i) {
        label(lines[i], 352, 482 + 23 * static_cast<float>(i), 504, 0.35F);
    }
    const auto reason = spellBlockedReason(selected);
    if (!m_spellOutcome.empty()) {
        label(m_spellOutcome, 352, 557, 504, 0.35F, Green);
    } else if (!reason.empty()) {
        label(reason, 352, 557, 504, 0.35F, LightGray);
    }
    label("Up / Down   Select spell", 258, 615, 235, 0.32F);
    label("Enter / A   Cast", 505, 615, 192, 0.32F, reason.empty() ? White : Gray);
}

void GLCharacterWindow::addEquipment() {
    const auto items = equipmentItems(m_glPlayer->getEquipment());
    for (size_t index = 0; index < items.size(); ++index) {
        const float y = 132 + 46 * static_cast<float>(index);
        const auto *item = items[index];
        addRowBackground(y, index == static_cast<size_t>(m_selectedSlot));
        label(slotNames[index], 414, y + 29, 110, 0.31F, LightGray);
        if (!item) {
            label("Empty", 530, y + 29, 238, 0.33F, LightGray);
            continue;
        }
        addItemToSlot(item, {369 * m_scale, (y + 7) * m_scale});
        label(item->getName(), 530, y + 29, 228, 0.35F);
        const auto *weapon = dynamic_cast<const WeaponItem *>(item);
        const auto bonus = weapon ? fmt::format("{:+} ATK", weapon->getAttackGain())
                                  : fmt::format("{:+} DEF", static_cast<const ArmorItem *>(item)->getDefenseGain());
        label(bonus, 761, y + 29, 98, 0.31F, White, 1);
    }
    rectangle(336, 465, 536, 104, Ink);
    const auto selectedIndex = static_cast<size_t>(m_selectedSlot);
    const auto *selected = items[selectedIndex];
    if (m_showUnequipNotice) {
        label("Unequip", 352, 497, 505, 0.4F);
        label("Not implemented yet.", 352, 535, 505, 0.36F);
        label("Enter / A   OK        Esc / B   Back", 28, 615, 844, 0.32F, White, 0.5F);
        return;
    }
    label("Up / Down   Select slot", 258, 615, 222, 0.32F);
    label("Enter / A   Unequip", 505, 615, 192, 0.32F, selected ? White : Gray);
    label(selected ? selected->getName() : slotNames[selectedIndex], 352, 497, 505, 0.4F);
    if (!selected) {
        label("Equip an item from Inventory to fill this slot.", 352, 535, 505, 0.33F, LightGray);
        return;
    }
    const auto &description = selected->getOptionalDescription();
    label(description.empty() ? fmt::format("Equipped in: {}", slotNames[selectedIndex]) : description,
          352, 535, 505, 0.33F, LightGray);
}

void GLCharacterWindow::addItemToSlot(const Item *item, Point<float> location) {
    const Texture *texture = &m_characterWindowIconsGLTexture.texture;
    int textureId = 0;
    unsigned int textureGLId = m_characterWindowIconsGLTexture.glTextureId;
    auto textureFromItemStore = m_itemStore->getTextureContainer().getTextureByName(item->getTextureName());
    if (textureFromItemStore.has_value() && m_texturesGLItemStore->contains(item->getTextureName())) {
        texture = &textureFromItemStore.value().get();
        textureId = item->getTextureIndex();
        textureGLId = m_texturesGLItemStore->at(item->getTextureName());
    }
    generateQuad(m_glObjects,
                    location,
                    {32 * m_scale, 32 * m_scale},
                    texture,
                    textureId,
                    textureGLId);
}

void GLCharacterWindow::gameWindowSizeChanged(const Size<> &size) {
    if (resizeSheet(size)) {
        generateGLElements();
    }
}

}  // namespace thewarrior::ui
