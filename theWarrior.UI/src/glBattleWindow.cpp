#include "glBattleWindow.hpp"
#include "battleAttackCalculation.hpp"
#include "fadeLoopAnimation.hpp"
#include "glColor.hpp"
#include "glObjectService.hpp"
#include "levelUpResult.hpp"
#include "monsterStore.hpp"
#include "randomUtils.hpp"
#include "shakingAnimation.hpp"
#include "spellStore.hpp"
#include "valueChangeAnimation.hpp"
#include "statsItem.hpp"
#include <SDL2/SDL_timer.h>
#include <algorithm>
#include <cstddef>
#include <fmt/core.h>
#include <fmt/format.h>
#include <iostream>
#include <map>
#include <memory>
#include <queue>
#include <random>
#include <ranges>
#include <stdexcept>
#include <string>
#include <vector>

using namespace thewarrior::models;
using namespace thewarrior::utils;

namespace thewarrior::ui {

GLBattleWindow::GLBattleWindow()
    : GLPopupWindow({800.0F, 600.0F}),
      m_slotsGLTexture({
          .texture = Texture(TextureInfo{
              .name = "battleLandscape",
              .filename = "battle_landscape.png",
              .width = 1536,
              .height = 512,
              .tileWidth = 512,
              .tileHeight = 512,
          }),
          .glTextureId = 0,
      }),
      m_monster(nullptr) {}

void GLBattleWindow::initialize(
    const std::string &resourcePath, std::shared_ptr<GLPlayer> glPlayer,
    std::shared_ptr<GLTextService> textService,
    std::shared_ptr<MonsterStore> monsterStore,
    std::shared_ptr<GameData> gameData,
    const std::map<std::string, unsigned int> *texturesGLMonsterStore,
    const std::map<std::string, std::shared_ptr<Mix_Chunk>> &spellSounds,
    std::shared_ptr<InputDevicesState> inputDevicesState,
    const std::shared_ptr<MenuSounds> &menuSounds) {

    GLPopupWindow::initialize("Battle", resourcePath, textService);
    m_glPlayer = glPlayer;
    m_monsterStore = monsterStore;
    m_gameData = gameData;
    m_texturesGLMonsterStore = texturesGLMonsterStore;
    m_spellSounds = spellSounds;
    m_inputDevicesState = inputDevicesState;
    m_menuSounds = menuSounds;
    m_textureService.loadTexture(m_slotsGLTexture);
    m_glTextActions.push_back(
        {.text = "Fight", .position = {1.0F, 400.0F}, .scale = 0.6F});
    m_glTextActions.push_back(
        {.text = "Spell", .position = {1.0F, 440.0F}, .scale = 0.6F});
    m_glTextActions.push_back(
        {.text = "Item", .position = {1.0F, 480.0F}, .scale = 0.6F});
    m_glTextActions.push_back(
        {.text = "Run", .position = {1.0F, 520.0F}, .scale = 0.6F});
    // Sounds
    m_playerDefeatMusic = std::shared_ptr<Mix_Music>(
        Mix_LoadMUS(fmt::format("{0}/sounds/playerDefeat.mp3", resourcePath).c_str()),
        Mix_FreeMusic);
    if (!m_playerDefeatMusic) {
        std::cerr << fmt::format("Mix_LoadMUS error: {0}\n", Mix_GetError());
    }
    m_restoreHealthSound = std::shared_ptr<Mix_Chunk>(
        Mix_LoadWAV(fmt::format("{0}/sounds/restoreHealth.wav", resourcePath).c_str()),
        Mix_FreeChunk);
    if (!m_restoreHealthSound) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
    m_attackSound = Mix_LoadWAV(
        fmt::format("{0}/sounds/attack.wav", m_resourcesPath).c_str());
    if (m_attackSound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
    m_attackMissSound = Mix_LoadWAV(
        fmt::format("{0}/sounds/attack_miss.wav", m_resourcesPath).c_str());
    if (m_attackMissSound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
    m_attackCriticalSound = Mix_LoadWAV(
        fmt::format("{0}/sounds/critical.wav", m_resourcesPath).c_str());
    if (m_attackCriticalSound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
    m_monsterAttackSound = Mix_LoadWAV(
        fmt::format("{0}/sounds/monster_attack.wav", m_resourcesPath).c_str());
    if (m_monsterAttackSound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
    m_victorySound = Mix_LoadWAV(
        fmt::format("{0}/sounds/victory.wav", m_resourcesPath).c_str());
    if (m_victorySound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
    m_bossDefeatSound = Mix_LoadWAV(
        fmt::format("{0}/sounds/bossDefeat.mp3", m_resourcesPath).c_str());
    if (m_bossDefeatSound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
    m_levelUpSound = Mix_LoadWAV(
        fmt::format("{0}/sounds/levelup.wav", m_resourcesPath).c_str());
    if (m_levelUpSound == nullptr) {
        std::cerr << fmt::format("Mix_LoadWAV error: {0}\n", Mix_GetError());
    }
}

GLBattleWindow::~GLBattleWindow() {
    Mix_FreeChunk(m_attackSound);
    Mix_FreeChunk(m_attackMissSound);
    Mix_FreeChunk(m_attackCriticalSound);
    Mix_FreeChunk(m_monsterAttackSound);
    Mix_FreeChunk(m_victorySound);
    Mix_FreeChunk(m_bossDefeatSound);
    Mix_FreeChunk(m_levelUpSound);
}

bool GLBattleWindow::initBattleShaders(const std::string &resourcesPath) {
    if (!m_bossDefeatOverlay.initialize(resourcesPath)) {
        m_lastError = m_bossDefeatOverlay.getLastError();
        return false;
    }
    m_monsterHealthShaderProgram = std::make_shared<GLShaderProgram>(
        fmt::format("{0}/shaders/monster_330_vs.glsl", resourcesPath),
        fmt::format("{0}/shaders/monster_330_fs.glsl", resourcesPath));
    if (!m_monsterHealthShaderProgram->compileShaders()) {
        m_lastError = m_monsterHealthShaderProgram->getLastError();
        return false;
    }
    if (!m_monsterHealthShaderProgram->linkShaders({"vertex"})) {
        m_lastError = m_monsterHealthShaderProgram->getLastError();
        return false;
    }
    return true;
}

void GLBattleWindow::reset() {
    m_battleLog = std::queue<std::string>();
    m_menuActionsPosition = 0;
    m_spellPosition = 0;
    m_battleSpells.clear();
    m_spellToCast.reset();
    m_spellSoundChannel = -1;
    m_spellDefenseBonus = 0;
    m_spellDefenseTurns = 0;
    m_currentBattleAction = BattleAction::PlayerTurn;
    m_pendingItemSlot = boost::none;
    m_defeatMusicState = DefeatMusicState::FadingOut;
    m_namedObjectsAnimations.clear();
    m_goldObtained = 0;
    m_experienceObtained = 0;
    m_levelUpResult.previous = m_glPlayer->getProgressionStats();
    m_levelUpResult.current = m_glPlayer->getProgressionStats();
    m_pendingLevelUpLogs = {};
    m_bossFlashOpacity = 0.0F;
    m_bossDefeatOpacity = 1.0F;
    m_bossDefeatShake = 0.0F;
    m_bossDefeatSoundPlayed = false;
    m_victorySoundPlayed = false;
    m_levelUpSoundPlayed = false;
}

void GLBattleWindow::update() {
    if (m_namedObjectsAnimations.contains(MonsterHPBarObj)) {
        m_namedObjectsAnimations[MonsterHPBarObj]->process();
    }
    if (m_namedObjectsAnimations.contains(MonsterShaking)) {
        m_namedObjectsAnimations[MonsterShaking]->process();
    }
    if (m_namedObjectsAnimations.contains(PlayerHPShaking)) {
        m_namedObjectsAnimations[PlayerHPShaking]->process();
    }
    if (m_currentBattleAction == BattleAction::PlayerSelectSpell &&
        m_inputDevicesState->getButtonBState() == InputElementState::Released) {
        m_menuSounds->playBack();
        m_currentBattleAction = BattleAction::PlayerTurn;
        generateGLElements();
        return;
    }
    if (m_currentBattleAction == BattleAction::PlayerTurn ||
        m_currentBattleAction == BattleAction::PlayerSelectSpell) {
        const Uint64 MS_BETWEEN_SELECTION_CHANGE = 110;
        auto inputUpTicks = m_inputDevicesState->getUpPressedTicks();
        if (m_inputDevicesState->getUpPressed() && inputUpTicks.has_value() &&
            (inputUpTicks.value() - m_lastMoveUpTicks) >
                MS_BETWEEN_SELECTION_CHANGE) {
            moveUpPressed();
            m_lastMoveUpTicks = inputUpTicks.value();
            return;
        }
        if (!m_inputDevicesState->getUpPressed()) {
            m_lastMoveUpTicks = 0;
        }
        auto inputDownTicks = m_inputDevicesState->getDownPressedTicks();
        if (m_inputDevicesState->getDownPressed() &&
            inputDownTicks.has_value() &&
            (inputDownTicks.value() - m_lastMoveDownTicks) >
                MS_BETWEEN_SELECTION_CHANGE) {
            moveDownPressed();
            m_lastMoveDownTicks = inputDownTicks.value();
            return;
        }
        if (!m_inputDevicesState->getDownPressed()) {
            m_lastMoveDownTicks = 0;
        }
        if (m_inputDevicesState->getButtonAState() == InputElementState::Released) {
            actionButtonPressed();
        }
    } else {
        if (SDL_GetTicks64() - m_actionStepStartTicks > m_actionStepNextTicks) {
            switch (m_currentBattleAction) {
            case BattleAction::PlayerTurn:
                break;
            case BattleAction::PlayerAttack:
                playerAttackWorkflow();
                break;
            case BattleAction::PlayerCastSpell:
                playerCastSpellWorkflow();
                break;
            case BattleAction::PlayerItem:
                playerItemWorkflow();
                break;
            case BattleAction::PlayerRanAway:
            case BattleAction::PlayerTryToRun:
                playerRunWorkflow();
                break;
            case BattleAction::BossDefeat:
                bossDefeatWorkflow();
                break;
            case BattleAction::PlayerWon:
                playerWonWorkflow();
                break;
            case BattleAction::PlayerGetReward:
                playerObtainRewardWorkflow();
                break;
            case BattleAction::PlayerLevelUp:
                playerObtainNewLevelWorkflow();
                break;
            case BattleAction::PlayerDied:
                playerDiedWorkflow();
                break;
            case BattleAction::MonsterTurn:
                monsterTurnWorkflow();
                break;
            case BattleAction::MonsterAttack:
                monsterAttackWorkflow();
                break;
            default:
                break;
            }
        }
    }
}

void GLBattleWindow::generateGLElements() {
    GLPopupWindow::generateGLElements();
    GLPopupWindow::freeGLObjects(m_monsterHPBarWindow);
    // Equipments
    auto equipment = m_glPlayer->getEquipment();
    addWindowPanel({260.0F, 60.0F}, {280.0F, 280.0F}, 17);
    addWindowPanel({30.0F, 60.0F}, {190.0F, 150.0F}, 17);
    addXCenteredTextObject(
        {.text = "Warrior", .position = {1.0F, 100.0F}, .scale = 0.5F}, 30.0F,
        190.0F);
    // HP Stat Text
    addXCenteredTextObject({
            .text = fmt::format("HP {0}/{1}", m_glPlayer->getStats().health,
                                m_glPlayer->getStats().maxHealth),
            .position = {1.0F, 140.0F},
            .scale = 0.5F,
        },
        30.0F, 190.0F);
    m_glPlayerHPStat = m_glTextObjects.back();
    m_glTextObjects.pop_back();
    addXCenteredTextObject({
            .text = fmt::format("MP {0}/{1}", m_glPlayer->getStats().magicPoint,
                                m_glPlayer->getStats().maxMagicPoint), 
            .position = {1.0F, 180.0F}, 
            .scale = 0.5F,}, 30.0F,
        190.0F);
    if (m_currentBattleAction == BattleAction::PlayerSelectSpell) {
        drawSpellMenu();
    } else {
        addWindowPanel({30.0F, 360.0F}, {190.0F, 180.0F}, 17);
        addWindowPanel({260.0F, 360.0F}, {510.0F, 200.0F}, 17);
        for (size_t i = 0; i < m_glTextActions.size(); i++) {
            auto actionElement = m_glTextActions.at(i);
            if (m_menuActionsPosition == i &&
                m_currentBattleAction == BattleAction::PlayerTurn) {
                rectangle(40, actionElement.position.y() - 27, 170, 36, Gold);
                actionElement.color = GLColor::Brown;
            }
            addXCenteredTextObject(actionElement, 30.0F, 190.0F);
        }
        auto battleLogCopy = m_battleLog;
        for (size_t i = 0; i < m_battleLog.size(); i++) {
            size_t colorIndex = (m_battleLog.size() - 1) - i;
            GLColor color = GLColor::Gray;
            if (colorIndex == 0) {
                color = GLColor::White;
            } else if (colorIndex == 1 || colorIndex == 2) {
                color = GLColor::LightGray;
            }
            addXCenteredTextObject({
                    .text = battleLogCopy.front(),
                    .position = {
                            1.0F,
                            395.0F + (static_cast<float>(i) * 30.0F) +
                                ((5.0F - static_cast<float>(m_battleLog.size())) *
                                 30.0F),
                        },
                    .scale = 0.38F,
                    .color = color,
                },
                260.0F, 510.0F);
            battleLogCopy.pop();
        }
    }
    GLPopupWindow::freeGLObjects(m_namedObjects);
    std::vector<GLObject> battleObjects;
    // More text icon
    m_glFormService->generateQuad(
        battleObjects,
        {m_windowLocation.x() + 499.0F, m_windowLocation.y() + 520.0F},
        {32.0F, 32.0F}, &m_windowGLTexture.texture, 25,
        m_windowGLTexture.glTextureId);
    // Map landscape
    generateQuad(m_glObjects, {270.0F, 70.0F}, {260.0F, 260.0F},
                 &m_slotsGLTexture.texture, m_battleLandscapeTextureIndex, m_slotsGLTexture.glTextureId);
    // Monster
    const auto *textureMonster =
        &m_monsterStore->getTextureContainer()
             .getTextureByName(m_monster->getTextureName())
             .value()
             .get();
    generateQuad(battleObjects, {325, 175}, {150, 150}, textureMonster,
                 m_monster->getTextureIndex(),
                 m_texturesGLMonsterStore->at(m_monster->getTextureName()));
    generateBoxQuad(m_monsterHPBarWindow, {335.0F, 325.0F}, {130.0F, 20.0F},
                    &m_windowGLTexture.texture, 8,
                    m_windowGLTexture.glTextureId, 16);
    generateQuad(battleObjects, {338.0F, 328.0F}, {124.0F, 14.0F},
                 &m_windowGLTexture.texture, 26, m_windowGLTexture.glTextureId);
    m_namedObjects[MoreTextObj] = battleObjects.at(0);
    m_namedObjects[MonsterObj] = battleObjects.at(1);
    m_namedObjects[MonsterHPBarObj] = battleObjects.at(2);
}

std::string GLBattleWindow::spellBlockedReason(const Spell &spell) const {
    const auto stats = m_glPlayer->getStats();
    if (stats.magicPoint < spell.getMpCost()) {
        return "Not enough MP";
    }
    if (spell.getEffectType() == SpellEffectType::HealthRestoration &&
        stats.health == stats.maxHealth) {
        return "HP is full";
    }
    if (spell.getMpCost() <= 0 || spell.getMagnitude() <= 0 ||
        (spell.getEffectType() == SpellEffectType::TemporaryDefense &&
         spell.getDurationInTurn() == 0)) {
        return "Incomplete spell data";
    }
    return {};
}

void GLBattleWindow::drawSpellMenu() {
    addWindowPanel({30, 360}, {740, 200}, 17);
    label("Esc / B   Back", 550, 537, 194, 0.34F, LightGray, 1);
    if (m_battleSpells.empty()) {
        label("No spells learned yet.", 50, 465, 700, 0.45F, White, 0.5F);
        return;
    }

    constexpr size_t rows = 4;
    const size_t first = (m_spellPosition / rows) * rows;
    const size_t end = std::min(first + rows, m_battleSpells.size());
    label("Spells", 56, 396, 180, 0.42F);
    label(fmt::format("{} / {}", m_spellPosition + 1, m_battleSpells.size()),
          240, 396, 105, 0.34F, LightGray, 1);
    rectangle(365, 382, 2, 156, Divider);
    for (size_t i = first; i < end; ++i) {
        const auto &spell = *m_battleSpells[i];
        const float y = 432.0F + 34.0F * static_cast<float>(i - first);
        const bool blocked = !spellBlockedReason(spell).empty();
        GLColor color = blocked ? Gray : White;
        if (i == m_spellPosition) {
            rectangle(48, y - 23, 305, 31, Gold);
            color = Brown;
        }
        label(spell.getName(), 56, y, 186, 0.4F, color);
        label(fmt::format("{} MP", spell.getMpCost()), 246, y, 99, 0.36F, color, 1);
    }

    const auto &selected = *m_battleSpells[m_spellPosition];
    const auto reason = spellBlockedReason(selected);
    label(reason.empty() ? "Available" : reason, 388, 396, 356, 0.4F,
          reason.empty() ? Green : White);
    auto description = selected.getDescription();
    // The font only has printable ASCII glyphs. Normalize before measuring.
    for (char &ch : description) {
        if (ch < 32 || ch > 126) {
            ch = ' ';
        }
    }
    std::vector<std::string> lines{description};
    m_textService->wrapLinesFromMaxScreenWidth(lines, 356, 0.36F);
    for (size_t i = 0; i < lines.size() && i < 4; ++i) {
        label(lines[i], 388, 430.0F + 25.0F * static_cast<float>(i), 356, 0.36F);
    }
}

void GLBattleWindow::render() {
    GLPopupWindow::render();
    drawPlayerHPStat(m_glPlayerHPStat);
    if (m_namedObjectsAnimations.contains(MoreTextObj)) {
        float moreTextTransparency =
            m_namedObjectsAnimations.contains(MoreTextObj)
                ? m_namedObjectsAnimations[MoreTextObj]->getValue()
                : 0.0F;
        m_glFormService->drawQuad(m_namedObjects.at(MoreTextObj),
                                  m_namedObjects.at(MoreTextObj).textureGLId,
                                  moreTextTransparency);
    }
    float monsterTransparency =
        m_namedObjectsAnimations.contains(MonsterObj)
            ? m_namedObjectsAnimations[MonsterObj]->getValue()
            : 0.0F;
    if (m_monster->getType() == MonsterType::Boss && m_monster->isDead()) {
        monsterTransparency = m_bossDefeatOpacity;
    }
    if (monsterTransparency > 0.0F || !m_monster->isDead()) {
        drawMonster(m_namedObjects.at(MonsterObj),
                    m_namedObjects.at(MonsterObj).textureGLId,
                    monsterTransparency);
    }
    if (m_monster->getType() == MonsterType::Boss && m_monster->isDead() &&
        m_bossDefeatOpacity <= 0.0F) {
        return;
    }
    for (const auto &obj : m_monsterHPBarWindow) {
        m_glFormService->drawQuad(obj, m_windowGLTexture.glTextureId,
                                  monsterTransparency);
    }
    drawMonsterHPBar(m_namedObjects.at(MonsterHPBarObj),
                     m_namedObjects.at(MonsterHPBarObj).textureGLId,
                     monsterTransparency);
    m_bossDefeatOverlay.render(m_bossFlashOpacity, 1.0F);
}

void GLBattleWindow::gameWindowSizeChanged(const Size<> &size) {
    GLPopupWindow::gameWindowSizeChanged(size);
    if (m_monster) {
        generateGLElements();
    }
}

void GLBattleWindow::prepareWindow(const std::string &id) {
    reset();
    auto monster = m_monsterStore->findMonster(id);
    if (!monster) {
        throw std::runtime_error(
            fmt::format("Unable to found the monster {0}", id));
    }
    m_monster = std::make_unique<Monster>(*monster);
    // Randomize the monster health
    std::uniform_int_distribution<> distributionMonsterHealth(
        m_monster->getHealthRange().first, m_monster->getHealthRange().second);
    int health = distributionMonsterHealth(RandomGenerator::instance());
    m_monster->setMaxHealth(health);
    m_monster->setHealth(health);
    setTitle(m_monster->getName());
    addBattleLog(fmt::format("You encountered a {}!", m_monster->getName()));
    generateGLElements();
    m_inputDevicesState->invalidateDirections();
}
    
void GLBattleWindow::setBattleLandscapeTextureIndex(int index) {
    m_battleLandscapeTextureIndex = index;
}

void GLBattleWindow::moveUpPressed() {
    auto &position = m_currentBattleAction == BattleAction::PlayerSelectSpell
                         ? m_spellPosition : m_menuActionsPosition;
    if (position > 0) {
        m_menuSounds->playMove();
        --position;
        generateGLElements();
    }
}

void GLBattleWindow::moveDownPressed() {
    const bool selectingSpell = m_currentBattleAction == BattleAction::PlayerSelectSpell;
    auto &position = selectingSpell ? m_spellPosition : m_menuActionsPosition;
    const auto count = selectingSpell ? m_battleSpells.size() : m_glTextActions.size();
    if (position + 1 < count) {
        m_menuSounds->playMove();
        ++position;
        generateGLElements();
    }
}

void GLBattleWindow::actionButtonPressed() {
    m_menuSounds->playClick();
    if (m_currentBattleAction == BattleAction::PlayerSelectSpell) {
        if (m_spellPosition < m_battleSpells.size()) {
            const auto &spell = *m_battleSpells[m_spellPosition];
            if (spellBlockedReason(spell).empty()) {
                onSpellSelected(spell);
            }
        }
        return;
    }

    if (m_menuActionsPosition == 0) {
        // Attack
        addBattleLog(
            fmt::format("You attack the {0}...", m_monster->getName()));
        startAction(BattleAction::PlayerAttack, 750);
    } else if (m_menuActionsPosition == 1) {
        m_battleSpells = m_gameData->getSpellStore().getSpellsForLevel(m_glPlayer->getLevel());
        m_spellPosition = 0;
        m_currentBattleAction = BattleAction::PlayerSelectSpell;
        generateGLElements();
    } else if (m_menuActionsPosition == 2) {
        m_itemRequested();
    } else if (m_menuActionsPosition == 3) {
        // Run
        addBattleLog("Attempting to run away...");
        startAction(BattleAction::PlayerTryToRun, 750);
    }
}

void GLBattleWindow::onSpellSelected(const Spell &spell) {
    m_spellToCast = std::make_shared<Spell>(spell);
    startAction(BattleAction::PlayerCastSpell, 750);
}

void GLBattleWindow::addBattleLog(const std::string &log) {
    if (m_battleLog.size() == 5) {
        m_battleLog.pop();
    }
    m_battleLog.push(log);
    generateGLElements();
}

void GLBattleWindow::startAction(BattleAction action, Uint64 timeLength) {
    m_currentBattleAction = action;
    m_actionStepStartTicks = SDL_GetTicks64();
    m_actionStepNextTicks = timeLength;
    if (action == BattleAction::PlayerDied) {
        m_defeatMusicState = DefeatMusicState::FadingOut;
        Mix_FadeOutMusic(750);
        m_inputDevicesState->reset();
    }
}

bool GLBattleWindow::useInventoryItem(size_t slot) {
    if (m_currentBattleAction != BattleAction::PlayerTurn || m_pendingItemSlot ||
        slot >= INVENTORY_MAX) {
        return false;
    }
    auto item = m_glPlayer->getInventory()->getItem(slot);
    const auto *statsItem = dynamic_cast<const StatsItem*>(item.get());
    if (!statsItem || statsItem->getStatChanging() != Stats::Vitality) {
        return false;
    }
    m_pendingItemSlot = slot;
    startAction(BattleAction::PlayerItem, 750);
    addBattleLog(fmt::format("You use a {}...", statsItem->getName()));
    return true;
}

void GLBattleWindow::playerItemWorkflow() {
    auto inventory = m_glPlayer->getInventory();
    auto item = m_pendingItemSlot ? inventory->getItem(*m_pendingItemSlot) : nullptr;
    const auto *statsItem = dynamic_cast<const StatsItem*>(item.get());
    if (!statsItem || statsItem->getStatChanging() != Stats::Vitality) {
        m_pendingItemSlot = boost::none;
        startAction(BattleAction::PlayerTurn, 0);
        addBattleLog("That item is no longer available.");
        return;
    }
    const auto previousHealth = m_glPlayer->getStats().health;
    inventory->dropItem(*m_pendingItemSlot);
    m_pendingItemSlot = boost::none;
    m_glPlayer->restoreHealth(static_cast<int>(statsItem->getGain()));
    if (m_restoreHealthSound) {
        Mix_PlayChannel(-1, m_restoreHealthSound.get(), 0);
    }
    startAction(BattleAction::MonsterTurn, 500);
    addBattleLog(fmt::format("You recovered {} HP!",
        m_glPlayer->getStats().health - previousHealth));
}

void GLBattleWindow::playerAttackWorkflow() {
    std::uniform_real_distribution<float> distributionHitChance(0.0F, 1.0F);
    const bool playerMissed = distributionHitChance(RandomGenerator::instance()) >=
        battleHitChance(m_glPlayer->getStats().attack, m_monster->getDefense());
    // Compute the potential damage
    // 1 on 16 to land a critical
    bool critical = false;
    float criticalBonus = 1.0F;
    std::uniform_int_distribution<> distributionCriticalChance(1, 16);
    if (distributionCriticalChance(RandomGenerator::instance()) == 1) {
        // Critical bonus from 1.5 to 2.0
        critical = true;
        std::uniform_real_distribution<> distributionCriticalBonus(1.5, 2.0);
        criticalBonus = static_cast<float>(
            distributionCriticalBonus(RandomGenerator::instance()));
    }
    std::uniform_real_distribution<> distributionRandomRoll(0.75, 1.0);
    auto randomRollValue =
        static_cast<float>(distributionRandomRoll(RandomGenerator::instance()));
    const int damage = battleHitDamage(m_glPlayer->getStats().attack,
        m_monster->getDefense(), criticalBonus, randomRollValue);
    if (playerMissed || damage <= 0) {
        Mix_PlayChannel(-1, m_attackMissSound, 0);
        addBattleLog("You missed your attack!");
        startAction(BattleAction::MonsterTurn, 500);
    } else {
        m_monster->reduceHealth(damage);
        if (critical) {
            Mix_PlayChannel(-1, m_attackCriticalSound, 0);
            m_namedObjectsAnimations[MonsterShaking] =
                std::make_shared<ShakingAnimation>(60, 4);
            addBattleLog(
                fmt::format("You struck critically! -{0} HP!", damage));
        } else {
            Mix_PlayChannel(-1, m_attackSound, 0);
            m_namedObjectsAnimations[MonsterShaking] =
                std::make_shared<ShakingAnimation>(25, 3);
            addBattleLog(fmt::format(
                "You hit and HPs have been reduced by {0}!", damage));
        }
        float oldMonsterHealthRatio = m_monster->getHealthRatio();
        m_namedObjectsAnimations[MonsterHPBarObj] =
            std::make_shared<ValueChangeAnimation>(
                oldMonsterHealthRatio, m_monster->getHealthRatio(), 0.075F);
        finishPlayerTurn();
    }
}

void GLBattleWindow::finishPlayerTurn() {
    if (m_monster->isDead()) {
        m_namedObjectsAnimations[MonsterObj] =
            std::make_shared<ValueChangeAnimation>(1.0F, 0.1F, 0.05F);
        addBattleLog(
            fmt::format("You have defeated the {0}", m_monster->getName()));
        std::uniform_int_distribution<> distributionGoldReward(
            m_monster->getGoldRewardRange().first,
            m_monster->getGoldRewardRange().second);
        m_goldObtained =
            distributionGoldReward(RandomGenerator::instance());
        if (m_goldObtained > 0) {
            m_glPlayer->addGold(m_goldObtained);
        }
        std::uniform_int_distribution<> distributionExpReward(
            m_monster->getExperienceRewardRange().first,
            m_monster->getExperienceRewardRange().second);
        m_experienceObtained =
            distributionExpReward(RandomGenerator::instance());
        m_levelUpResult = m_glPlayer->addExperience(m_experienceObtained);
        if (m_goldObtained > 0 || m_levelUpResult.didLevelUp()) {
            m_namedObjectsAnimations[MoreTextObj] =
                std::make_shared<FadeLoopAnimation>(0.1F, 1.0F, 0.01F);
        }
        if (m_monster->getType() == MonsterType::Boss) {
            startAction(BattleAction::BossDefeat, 1500);
        } else {
            startAction(BattleAction::PlayerWon, 1000);
        }
    } else {
        startAction(BattleAction::MonsterTurn, 500);
    }
}

void GLBattleWindow::playerCastSpellWorkflow() {
    auto blockedReason = m_spellToCast ? spellBlockedReason(*m_spellToCast)
                                       : "No spell selected.";
    if (blockedReason.empty() &&
        (m_glPlayer->isDead() || !m_monster || m_monster->isDead() ||
         !m_spellToCast->isUnlockedAtLevel(m_glPlayer->getLevel()))) {
        blockedReason = "The spell cannot be cast.";
    }
    if (!blockedReason.empty()) {
        m_spellToCast.reset();
        m_spellSoundChannel = -1;
        startAction(BattleAction::PlayerTurn, 0);
        addBattleLog(blockedReason);
        return;
    }

    const auto &spell = *m_spellToCast;
    std::shared_ptr<Mix_Chunk> spellSoundEffectChunk = nullptr;
    if (m_spellSounds.contains(spell.getId())) {
        spellSoundEffectChunk = m_spellSounds.at(spell.getId());
    }
    std::string outcome;
    switch (spell.getEffectType()) {
    case SpellEffectType::DirectDamage: {
        if (m_spellSoundChannel >= 0) {
            if (Mix_Playing(m_spellSoundChannel) != 0) {
                return;
            }
            m_spellSoundChannel = -1;
        } else if (spellSoundEffectChunk != nullptr) {
            addBattleLog(fmt::format("You cast {0}...", spell.getName()));
            m_spellSoundChannel = Mix_PlayChannel(-1, spellSoundEffectChunk.get(), 0);
            if (m_spellSoundChannel >= 0) {
                return;
            }
        }
        const auto previousHealth = m_monster->getHealth();
        const auto previousRatio = m_monster->getHealthRatio();
        m_monster->reduceHealth(spell.getMagnitude());
        m_namedObjectsAnimations[MonsterShaking] = std::make_shared<ShakingAnimation>(25, 3);
        m_namedObjectsAnimations[MonsterHPBarObj] = std::make_shared<ValueChangeAnimation>(
            previousRatio, m_monster->getHealthRatio(), 0.075F);
        outcome = fmt::format("{} dealt {} damage!", spell.getName(),
                              previousHealth - m_monster->getHealth());
        break;
    }
    case SpellEffectType::HealthRestoration: {
        const auto stats = m_glPlayer->getStats();
        if (m_spellSoundChannel >= 0) {
            if (Mix_Playing(m_spellSoundChannel) != 0) {
                return;
            }
            m_spellSoundChannel = -1;
        } else if (spellSoundEffectChunk != nullptr) {
            addBattleLog(fmt::format("You cast {0}...", spell.getName()));
            m_spellSoundChannel = Mix_PlayChannel(-1, spellSoundEffectChunk.get(), 0);
            if (m_spellSoundChannel >= 0) {
                return;
            }
        }
        const int restored = std::min(spell.getMagnitude(), stats.maxHealth - stats.health);
        m_glPlayer->restoreHealth(restored);
        outcome = fmt::format("{} restored {} HP!", spell.getName(), restored);
        break;
    }
    case SpellEffectType::TemporaryDefense:
        if (m_spellSoundChannel >= 0) {
            if (Mix_Playing(m_spellSoundChannel) != 0) {
                return;
            }
            m_spellSoundChannel = -1;
        } else if (spellSoundEffectChunk != nullptr) {
            addBattleLog(fmt::format("You cast {0}...", spell.getName()));
            m_spellSoundChannel = Mix_PlayChannel(-1, spellSoundEffectChunk.get(), 0);
            if (m_spellSoundChannel >= 0) {
                return;
            }
        }
        m_spellDefenseBonus = spell.getMagnitude();
        m_spellDefenseTurns = spell.getDurationInTurn();
        outcome = fmt::format("{} raised your defense!", spell.getName());
        break;
    }
    m_glPlayer->reduceMagicPoint(spell.getMpCost());
    m_spellToCast.reset();
    addBattleLog(outcome);
    finishPlayerTurn();
}

void GLBattleWindow::playerRunWorkflow() {
    if (m_currentBattleAction == BattleAction::PlayerTryToRun) {
        // If player's attack is >= than monster defense then 9 on 10 to run
        // away else one chance MonsterDefense-PlayerAttack to a maximum of 10.
        bool runAway = false;
        // You cannot run away against a boss
        if (m_monster->getType() != MonsterType::Boss) {
            float difference =
                m_monster->getDefense() - m_glPlayer->getStats().attack;
            if (difference > 10.0F) {
                difference = 10.0F;
            }
            if (difference <= 0.0F) {
                std::uniform_int_distribution<> distributionAttemptingToRun(1,
                                                                            10);
                if (distributionAttemptingToRun(RandomGenerator::instance()) >
                    1) {
                    runAway = true;
                }
            } else {
                std::uniform_int_distribution<> distributionAttemptingToRun(
                    1, static_cast<int>(ceil(difference)));
                if (distributionAttemptingToRun(RandomGenerator::instance()) ==
                    1) {
                    runAway = true;
                }
            }
        }
        if (runAway) {
            startAction(BattleAction::PlayerRanAway, 750);
            addBattleLog("You ran away!");
        } else {
            m_currentBattleAction = BattleAction::PlayerTurn;
            m_menuActionsPosition = 0;
            addBattleLog("Couldn't escape! Battle continues...");
            startAction(BattleAction::MonsterTurn, 500);
        }
    } else if (m_currentBattleAction == BattleAction::PlayerRanAway) {
        m_battleCompleted();
    }
}

void GLBattleWindow::bossDefeatWorkflow() {
    if (!m_bossDefeatSoundPlayed) {
        m_namedObjectsAnimations.erase(MonsterShaking);
        startAction(BattleAction::BossDefeat, 0);
        if (m_bossDefeatSound != nullptr) {
            Mix_PlayChannel(-1, m_bossDefeatSound, 0);
        }
        m_bossDefeatSoundPlayed = true;
    }
    constexpr Uint64 FlashDuration = 1220;
    constexpr Uint64 FlashInterval = 1040;
    constexpr Uint64 FlashesDuration = FlashInterval * 2;
    constexpr Uint64 FadeDuration = 2100;
    const Uint64 elapsed = SDL_GetTicks64() - m_actionStepStartTicks;
    if (elapsed < FlashesDuration) {
        const Uint64 flashElapsed = elapsed % FlashInterval;
        m_bossFlashOpacity = flashElapsed < FlashDuration
                                 ? 1.0F - (static_cast<float>(flashElapsed) /
                                           static_cast<float>(FlashDuration))
                                 : 0.0F;
        return;
    }
    m_bossFlashOpacity = 0.0F;
    const Uint64 fadeElapsed = elapsed - FlashesDuration;
    if (fadeElapsed < FadeDuration) {
        m_bossDefeatOpacity = 1.0F - (static_cast<float>(fadeElapsed) /
                                      static_cast<float>(FadeDuration));
        m_bossDefeatShake =
            (fadeElapsed / 30 % 2 == 0 ? 14.0F : -14.0F) * m_bossDefeatOpacity;
        return;
    }
    m_bossDefeatOpacity = 0.0F;
    m_bossDefeatShake = 0.0F;
    startAction(BattleAction::PlayerWon, 0);
}

void GLBattleWindow::playerWonWorkflow() {
    if (!m_victorySoundPlayed && m_monster->getType() != MonsterType::Boss) {
        Mix_PlayChannel(-1, m_victorySound, 0);
        m_victorySoundPlayed = true;
    }
    if (m_namedObjectsAnimations.contains(MoreTextObj)) {
        m_namedObjectsAnimations[MoreTextObj]->process();
    }
    m_namedObjectsAnimations[MonsterObj]->process();
    if (m_inputDevicesState->getButtonAState() == InputElementState::Released) {
        if (!m_levelUpResult.didLevelUp()) {
            m_namedObjectsAnimations.erase(MoreTextObj);
        }
        m_currentBattleAction = BattleAction::PlayerGetReward;
        addBattleLog(fmt::format("You obtain {0} gold and {1} experience!",
                                 m_goldObtained, m_experienceObtained));
    }
}

void GLBattleWindow::playerObtainRewardWorkflow() {
    if (!m_namedObjectsAnimations[MonsterObj]->isCompleted()) {
        m_namedObjectsAnimations[MonsterObj]->process();
    }
    if (m_namedObjectsAnimations.contains(MoreTextObj)) {
        m_namedObjectsAnimations[MoreTextObj]->process();
    }
    if (m_inputDevicesState->getButtonAState() != InputElementState::Released) {
        return;
    }
    if (!m_levelUpResult.didLevelUp()) {
        m_battleCompleted();
        return;
    }

    const int maxHealthGain = m_levelUpResult.getMaxHealthGain();
    if (maxHealthGain > 0) {
        m_pendingLevelUpLogs.push(fmt::format("Max HP +{}", maxHealthGain));
    }
    const int maxMagicPointsGain = m_levelUpResult.getMaxMagicPointsGain();
    if (maxMagicPointsGain > 0) {
        m_pendingLevelUpLogs.push(fmt::format("Max MP +{}", maxMagicPointsGain));
    }
    const int strengthGain = m_levelUpResult.getStrengthGain();
    if (strengthGain > 0) {
        m_pendingLevelUpLogs.push(fmt::format("Strength +{}", strengthGain));
    }
    const int agilityGain = m_levelUpResult.getAgilityGain();
    if (agilityGain > 0) {
        m_pendingLevelUpLogs.push(fmt::format("Agility +{}", agilityGain));
    }

    // New spell unlocked?
    const auto &spellStore = m_gameData->getSpellStore();
    auto newlyUnlockedSpells = spellStore.getNewlyUnlockedSpells(m_levelUpResult.previous.level, 
                                                                 m_levelUpResult.current.level);
    if (!newlyUnlockedSpells.empty()) {
        std::ranges::for_each(newlyUnlockedSpells, [this](const auto &spell) {
            m_pendingLevelUpLogs.push(fmt::format("You learned {}!", spell->getName()));
        });
    }

    if (m_pendingLevelUpLogs.empty()) {
        m_namedObjectsAnimations.erase(MoreTextObj);
    }
    m_currentBattleAction = BattleAction::PlayerLevelUp;
    addBattleLog(fmt::format("Level Up! You have reached level {}!",
                             m_glPlayer->getLevel()));
}

void GLBattleWindow::playerObtainNewLevelWorkflow() {
    if (!m_levelUpSoundPlayed) {
        Mix_PlayChannel(-1, m_levelUpSound, 0);
        m_levelUpSoundPlayed = true;
    }
    if (!m_namedObjectsAnimations[MonsterObj]->isCompleted()) {
        m_namedObjectsAnimations[MonsterObj]->process();
    }
    if (m_namedObjectsAnimations.contains(MoreTextObj)) {
        m_namedObjectsAnimations[MoreTextObj]->process();
    }
    if (m_inputDevicesState->getButtonAState() != InputElementState::Released) {
        return;
    }
    if (m_pendingLevelUpLogs.empty()) {
        m_battleCompleted();
        return;
    }

    addBattleLog(m_pendingLevelUpLogs.front());
    m_pendingLevelUpLogs.pop();
    if (m_pendingLevelUpLogs.empty()) {
        m_namedObjectsAnimations.erase(MoreTextObj);
    }
}

void GLBattleWindow::playerDiedWorkflow() {
    if (m_defeatMusicState == DefeatMusicState::FadingOut) {
        if (Mix_PlayingMusic() != 0) {
            return;
        }
        if (m_playerDefeatMusic && Mix_FadeInMusic(m_playerDefeatMusic.get(), 0, 750) == 0) {
            m_defeatMusicState = DefeatMusicState::Playing;
            return;
        }
        if (m_playerDefeatMusic) {
            std::cerr << fmt::format("Mix_FadeInMusic error: {0}\n", Mix_GetError());
        }
    } else if (m_defeatMusicState != DefeatMusicState::Playing || Mix_PlayingMusic() != 0) {
        return;
    }
    m_defeatMusicState = DefeatMusicState::WaitingForInput;
    m_inputDevicesState->reset();
    addBattleLog("Press any key to return to the main menu.");
}

bool GLBattleWindow::isPlayerDefeated() const {
    return m_currentBattleAction == BattleAction::PlayerDied;
}

void GLBattleWindow::processDefeatInput(const SDL_Event &event) {
    if (!isPlayerDefeated() || m_defeatMusicState != DefeatMusicState::WaitingForInput) {
        return;
    }
    const bool keyPressed = event.type == SDL_KEYDOWN && event.key.repeat == 0;
    const bool controllerPressed = event.type == SDL_CONTROLLERBUTTONDOWN ||
        event.type == SDL_JOYBUTTONDOWN;
    if (keyPressed || controllerPressed) {
        m_defeatMusicState = DefeatMusicState::Confirmed;
        m_inputDevicesState->suppressUntilRelease(event);
        m_defeatConfirmed();
    }
}

void GLBattleWindow::monsterTurnWorkflow() {
    // Decide if the monster attack, cast a spell or heal itself
    startAction(BattleAction::MonsterAttack, 500);
    addBattleLog(fmt::format("The {0} attack...", m_monster->getName()));
    generateGLElements();
}

void GLBattleWindow::monsterAttackWorkflow() {
    const float defense =
        m_glPlayer->getStats().defense + static_cast<float>(m_spellDefenseBonus);
    std::uniform_real_distribution<float> distributionHitChance(0.0F, 1.0F);
    const bool monsterMissed = distributionHitChance(RandomGenerator::instance()) >=
        battleHitChance(m_monster->getAttack(), defense);
    // Compute the potential damage
    // 1 on 32 to land a critical
    bool critical = false;
    float criticalBonus = 1.0F;
    std::uniform_int_distribution<> distributionCriticalChance(1, 32);
    if (distributionCriticalChance(RandomGenerator::instance()) == 1) {
        // Critical bonus from 1.3 to 1.5
        critical = true;
        std::uniform_real_distribution<> distributionCriticalBonus(1.3, 1.5);
        criticalBonus = static_cast<float>(
            distributionCriticalBonus(RandomGenerator::instance()));
    }
    std::uniform_real_distribution<> distributionRandomRoll(0.75, 1.0);
    auto randomRollValue =
        static_cast<float>(distributionRandomRoll(RandomGenerator::instance()));
    const int damage = battleHitDamage(m_monster->getAttack(),
        defense / 2.0F, criticalBonus, randomRollValue);
    if (monsterMissed || damage <= 0) {
        Mix_PlayChannel(-1, m_attackMissSound, 0);
        startAction(BattleAction::PlayerTurn, 500);
        addBattleLog(
            fmt::format("The {0} missed its attack!", m_monster->getName()));
    } else {
        Mix_PlayChannel(-1, m_monsterAttackSound, 0);
        m_namedObjectsAnimations[MonsterObj] =
            std::make_shared<ValueChangeAnimation>(1.0F, 0.1F, 0.05F);
        m_glPlayer->reduceHealth(damage);
        if (critical) {
            m_namedObjectsAnimations[PlayerHPShaking] =
                std::make_shared<ShakingAnimation>(60, 4);
            addBattleLog(fmt::format("{0} landed a crit -{1} HP lost!",
                                     m_monster->getName(), damage));
        } else {
            m_namedObjectsAnimations[PlayerHPShaking] =
                std::make_shared<ShakingAnimation>(25, 3);
            addBattleLog(fmt::format("{0} hit! You lost {1} HP!",
                                     m_monster->getName(), damage));
        }
        if (m_glPlayer->isDead()) {
            addBattleLog("You are dead...");
            startAction(BattleAction::PlayerDied, 500);
        } else {
            startAction(BattleAction::PlayerTurn, 500);
            generateGLElements();
        }
    }
    if (m_spellDefenseTurns > 0 && --m_spellDefenseTurns == 0) {
        m_spellDefenseBonus = 0;
        if (!m_glPlayer->isDead()) {
            addBattleLog("Your defense bonus wore off.");
        }
    }
}

void GLBattleWindow::drawPlayerHPStat(const GLTextObject &textObject) {
    GLTextObject textObjectToDraw = textObject;
    if (m_namedObjectsAnimations.contains(PlayerHPShaking) &&
        !m_namedObjectsAnimations.at(PlayerHPShaking)->isCompleted()) {
        textObjectToDraw.position.setX(
            textObjectToDraw.position.x() +
            m_namedObjectsAnimations.at(PlayerHPShaking)->getValue());
    }
    m_glFormService->drawText(textObjectToDraw);
}

void GLBattleWindow::drawMonster(const GLObject &glObject,
                                 GLuint textureGLIndex, float transparency) {
    m_monsterHealthShaderProgram->use();
    GLint uniformTransparency = glGetUniformLocation(
        m_monsterHealthShaderProgram->getShaderProgramID(), "transparency");
    glUniform1f(uniformTransparency, transparency);
    glUniform1f(
        glGetUniformLocation(m_monsterHealthShaderProgram->getShaderProgramID(),
                             "widthScale"),
        1.0F);
    glUniform1f(
        glGetUniformLocation(m_monsterHealthShaderProgram->getShaderProgramID(),
                             "screenWidth"),
        m_screenSize.width());
    float translationX =
        m_namedObjectsAnimations.contains(MonsterShaking) &&
                !m_namedObjectsAnimations.at(MonsterShaking)->isCompleted()
            ? m_namedObjectsAnimations.at(MonsterShaking)->getValue()
            : 0.0F;
    translationX += m_bossDefeatShake;
    glUniform2f(
        glGetUniformLocation(m_monsterHealthShaderProgram->getShaderProgramID(),
                             "translation"),
        translationX, 0.0F);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureGLIndex);
    glBindVertexArray(glObject.vao);
    glBindBuffer(GL_ARRAY_BUFFER, glObject.vboPosition);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, glObject.vboColor);
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, glObject.vboTexture);
    glEnableVertexAttribArray(2);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glDisableVertexAttribArray(2);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(0);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void GLBattleWindow::drawMonsterHPBar(const GLObject &glObject,
                                      GLuint textureGLIndex,
                                      float transparency) {
    m_monsterHealthShaderProgram->use();
    GLint uniformTransparency = glGetUniformLocation(
        m_monsterHealthShaderProgram->getShaderProgramID(), "transparency");
    glUniform1f(uniformTransparency, transparency);
    float health =
        m_namedObjectsAnimations.contains(MonsterHPBarObj) &&
                !m_namedObjectsAnimations.at(MonsterHPBarObj)->isCompleted()
            ? m_namedObjectsAnimations.at(MonsterHPBarObj)->getValue()
            : m_monster->getHealthRatio();
    glUniform1f(
        glGetUniformLocation(m_monsterHealthShaderProgram->getShaderProgramID(),
                             "widthScale"),
        health);
    glUniform1f(
        glGetUniformLocation(m_monsterHealthShaderProgram->getShaderProgramID(),
                             "screenWidth"),
        m_screenSize.width());
    glUniform2f(
        glGetUniformLocation(m_monsterHealthShaderProgram->getShaderProgramID(),
                             "translation"),
        0.0F, 0.0F);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureGLIndex);
    glBindVertexArray(glObject.vao);
    glBindBuffer(GL_ARRAY_BUFFER, glObject.vboPosition);
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, glObject.vboColor);
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, glObject.vboTexture);
    glEnableVertexAttribArray(2);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glDisableVertexAttribArray(2);
    glDisableVertexAttribArray(1);
    glDisableVertexAttribArray(0);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

} // namespace thewarrior::ui
