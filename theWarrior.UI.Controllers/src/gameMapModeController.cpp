#include <algorithm>
#include <fmt/chrono.h>
#include <cstddef>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include "gameDataStorage.hpp"
#include "gameMapModeController.hpp"
#include "gameState.hpp"
#include "gameStateMetadata.hpp"
#include "gameStateStorage.hpp"
#include "goldFoundMessage.hpp"
#include "goldFoundMessageDTO.hpp"
#include "iGameStateRepository.hpp"
#include "itemFoundMessage.hpp"
#include "itemFoundMessageDTO.hpp"
#include "itemStore.hpp"
#include "itemStoreStorage.hpp"
#include "monsterStoreStorage.hpp"
#include "npcDialogueMessage.hpp"
#include "npcDialogueMessageDTO.hpp"
#include "saveGamePaths.hpp"
#include "specialFolders.hpp"
#include "sqliteGameStateRepository.hpp"

using namespace thewarrior::models;
using namespace thewarrior::storage;
using namespace thewarrior::ui::models;
namespace fs = std::filesystem;

namespace thewarrior::ui::controllers {

GameMapModeController::GameMapModeController()
    : m_gameData(std::make_shared<GameData>()),
    m_itemStore(std::make_shared<ItemStore>()),
    m_monsterStore(std::make_shared<MonsterStore>()),
    m_messagePipeline(std::make_shared<MessagePipeline>()) {}

void GameMapModeController::initialize(const std::string &resourcesPath,
                                       std::shared_ptr<thewarrior::models::WorldState> worldState,
                                       const std::set<thewarrior::models::StoryId> &completedStoryIds) {
    m_resourcesPath = resourcesPath;
    m_worldState = worldState;
    m_completedStoryIds = completedStoryIds;
}

const std::string &GameMapModeController::getResourcesPath() const {
    return m_resourcesPath;
}

const std::string &GameMapModeController::getCurrentMapName() const {
    return m_worldState->getCurrentMapName();
}

const std::string &GameMapModeController::getLastError() const {
    return m_lastError;
}

std::shared_ptr<GameData> GameMapModeController::getGameData() {
    return m_gameData;
}

std::shared_ptr<ItemStore> GameMapModeController::getItemStore() {
    return m_itemStore;
}

std::shared_ptr<MonsterStore> GameMapModeController::getMonsterStore() {
    return m_monsterStore;
}

std::shared_ptr<thewarrior::models::WorldState> GameMapModeController::getWorldState() {
    return m_worldState;
}

const std::set<thewarrior::models::StoryId> &GameMapModeController::getCompletedStoryIds() const {
    return m_completedStoryIds;
}

const Point<> &GameMapModeController::getPlayerPosition() const {
    return m_worldState->getPlayerPosition();
}

 ItemDTO GameMapModeController::findItem(const std::string &id) const {
    ItemDTO dto;
    const auto item = m_itemStore->findItem(id);
    if (item) {
        dto.id = item->getId();
        dto.name = item->getName();
        dto.textureName = item->getTextureName();
        dto.textureIndex = item->getTextureIndex();
    }
    return dto;
}

bool GameMapModeController::isMessageDisplayed() const {
    auto currentMessage = m_messagePipeline->getCurrentMessage();
    return currentMessage != nullptr && currentMessage->isDisplayed();
}

std::shared_ptr<MessageDTO> GameMapModeController::getCurrentMessage() {
    return createMessageDTOFromMessage(m_messagePipeline->getCurrentMessage());
}

size_t GameMapModeController::getMessageCount() const {
    return m_messagePipeline->getMessageCount();
}

std::shared_ptr<MessagePipeline> GameMapModeController::getMessagePipeline() {
    return m_messagePipeline;
}

bool GameMapModeController::isTileActionAlreadyProcessed(const std::string &mapName, int tileIndex) const {
    return m_worldState->isTileActionAlreadyProcessed(mapName, tileIndex);
}

bool GameMapModeController::isTileOccupyByNPC(const thewarrior::models::Point<> &position) {
    return std::ranges::any_of(m_worldState->getAllNPCPositions(), [position](const Point<size_t> &coord) {
        return coord == Point<size_t>(static_cast<size_t>(position.x()),
                                      static_cast<size_t>(position.y()));
    });
}

bool GameMapModeController::isStoryIdCompleted(const StoryId &storyId) const {
    return m_completedStoryIds.contains(storyId);
}

void GameMapModeController::setCurrentMapName(const std::string &mapName) const {
    m_worldState->setCurrentMapName(mapName);
}

void GameMapModeController::setPlayerPosition(const Point<> &position) {
    m_worldState->setPlayerPosition(position);
}

void GameMapModeController::clearNPCsWorldState() {
    m_worldState->clearNPCsState();
}

void GameMapModeController::acknowledgeMessage() {
    m_messagePipeline->deleteCurrentMessage();
}

bool GameMapModeController::addItemToInventory(Player *player, const std::string &id) {
    auto item = m_itemStore->findItem(id);
    if (player == nullptr || item == nullptr) {
        return false;
    }
    return player->getInventory()->addItem(item);
}

void GameMapModeController::awardGoldToPlayer(Player *player, unsigned int amount) {
    player->addGold(static_cast<int>(amount));
}

void GameMapModeController::addMessageToPipeline(std::unique_ptr<MessageDTO> messageDTO) {
    auto message = createMessageFromMessageDTO(std::move(messageDTO));
    if (message != nullptr) {
        m_messagePipeline->addMessage(message);
    }
}

void GameMapModeController::deleteCurrentMessage() {
    m_messagePipeline->deleteCurrentMessage();
}

void GameMapModeController::displayCurrentMessage() {
    auto currentMessage = m_messagePipeline->getCurrentMessage();
    if (currentMessage) {
        currentMessage->setDisplayed(std::chrono::_V2::system_clock::now());
    }
}

bool GameMapModeController::currentNPCDialogueMessageHasNextPage() const {
    auto currentMessage = m_messagePipeline->getCurrentMessage();
    if (!currentMessage || currentMessage->getType() != MessageType::NPCDialogueMessage) {
        return false;
    }

    auto *npcDialogueMessage = dynamic_cast<NPCDialogueMessage *>(currentMessage.get());
    return npcDialogueMessage != nullptr && npcDialogueMessage->hasNextPage(NPCDialogueLinesPerPage);
}

void GameMapModeController::advanceCurrentNPCDialogueMessagePage() {
    auto currentMessage = m_messagePipeline->getCurrentMessage();
    if (!currentMessage || currentMessage->getType() != MessageType::NPCDialogueMessage) {
        return;
    }

    auto *npcDialogueMessage = dynamic_cast<NPCDialogueMessage *>(currentMessage.get());
    if (npcDialogueMessage != nullptr) {
        npcDialogueMessage->advancePage(NPCDialogueLinesPerPage);
    }
}

std::shared_ptr<Message> GameMapModeController::createMessageFromMessageDTO(std::unique_ptr<MessageDTO> dto) const {
    if (!dto) {
        return nullptr;
    }

    switch (dto->getType()) {
        case MessageDTOType::Message:
            return std::make_shared<Message>(dto->message, dto->maxDurationInMilliseconds, dto->scale);
        case MessageDTOType::ItemFoundMessage:
            {
                auto *itemFoundMsgDTO = dynamic_cast<ItemFoundMessageDTO *>(dto.get());
                return std::make_shared<ItemFoundMessage>(itemFoundMsgDTO->message,
                        itemFoundMsgDTO->maxDurationInMilliseconds,
                        itemFoundMsgDTO->scale,
                        itemFoundMsgDTO->itemId,
                        itemFoundMsgDTO->textureName);
            }
        case MessageDTOType::GoldFoundMessage:
            {
                auto *goldMsgDTO = dynamic_cast<GoldFoundMessageDTO *>(dto.get());
                return std::make_shared<GoldFoundMessage>(goldMsgDTO->message,
                        goldMsgDTO->maxDurationInMilliseconds,
                        goldMsgDTO->scale,
                        goldMsgDTO->goldAmount);
            }
        case MessageDTOType::NPCDialogueMessage: 
            {
                auto *npcDialogueMsgDTO = dynamic_cast<NPCDialogueMessageDTO *>(dto.get());
                return std::make_shared<NPCDialogueMessage>(npcDialogueMsgDTO->message,
                        npcDialogueMsgDTO->maxDurationInMilliseconds,
                        npcDialogueMsgDTO->scale,
                        npcDialogueMsgDTO->npcId,
                        npcDialogueMsgDTO->dialogueLines);
            }
        default:
            return nullptr;
    }
}

std::unique_ptr<MessageDTO> GameMapModeController::createMessageDTOFromMessage(std::shared_ptr<Message> message) const {
    if (!message) {
        return nullptr;
    }
    std::unique_ptr<MessageDTO> retval = nullptr;
    switch (message->getType()) {
        case MessageType::Message:
            retval = std::make_unique<MessageDTO>();
            break;
        case MessageType::ItemFoundMessage:
            {
                retval = std::make_unique<ItemFoundMessageDTO>();
                auto *itemFoundMessage = dynamic_cast<ItemFoundMessage *>(message.get());
                auto *dto = dynamic_cast<ItemFoundMessageDTO *>(retval.get());
                dto->itemId = itemFoundMessage->getItemId();
                dto->textureName = itemFoundMessage->getTextureName();
                break;
            }
        case MessageType::GoldFoundMessage:
            {
                retval = std::make_unique<GoldFoundMessageDTO>();
                auto *goldFoundMessage = dynamic_cast<GoldFoundMessage *>(message.get());
                auto *dto = dynamic_cast<GoldFoundMessageDTO *>(retval.get());
                dto->goldAmount = goldFoundMessage->getGoldAmount();
                break;
            }
        case MessageType::NPCDialogueMessage:
            {
                retval = std::make_unique<NPCDialogueMessageDTO>();
                auto *npcDialogueMessage = dynamic_cast<NPCDialogueMessage *>(message.get());
                auto *dto = dynamic_cast<NPCDialogueMessageDTO *>(retval.get());
                dto->npcId = npcDialogueMessage->getNPCId();
                dto->dialogueLines = npcDialogueMessage->getDialogueLines();
                dto->currentLineIndex = npcDialogueMessage->getCurrentLineIndex();
                dto->hasNextPage = (npcDialogueMessage->getCurrentLineIndex() + NPCDialogueLinesPerPage) < npcDialogueMessage->getDialogueLines().size();
                break;
            }
        default:
            break;
    }
    retval->message = message->getMessage();
    retval->scale = message->getScale();
    retval->isDisplayed = message->isDisplayed();
    retval->isExpired = message->hasMessageExpired(std::chrono::_V2::system_clock::now());
    retval->maxDurationInMilliseconds = message->getMaxDurationInMilliseconds();
    return retval;
}

void GameMapModeController::addTileActionProcessed(const std::string &mapName, int tileIndex) {
    m_worldState->addTileActionProcessed(mapName, tileIndex);
}

bool GameMapModeController::loadGameData(const std::string &filePath) {
    GameDataStorage storage;
    m_gameData = std::make_shared<GameData>();
    try {
        storage.loadGameData(filePath, m_gameData);
        m_itemStore = std::make_shared<ItemStore>(m_gameData->getItemStore());
        return true;
    }
    catch(const std::exception &err) {
        m_lastError = err.what();
    }
    return false;
}

bool GameMapModeController::loadMonsterStore(const std::string &filePath) {
    storage::MonsterStoreStorage storage;
    try {
        storage.loadMonsterStore(filePath, m_monsterStore);
        return true;
    }
    catch(const std::exception &err) {
        m_lastError = err.what();
    }
    return false;
}

bool GameMapModeController::saveGameState(thewarrior::models::Player &player) {
    auto now = std::chrono::system_clock::now();
    auto t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif
    std::string filename = fmt::format("{}_{:%Y-%m-%d-%H-%M-%S}.bak", player.getName(), tm);
    std::string fullPath = fs::path(utils::SpecialFolders::getSaveGameDirectory()) / filename;

    // Create the save game file
    GameStateStorage storage;
    GameState gameState(player, *m_worldState, m_completedStoryIds);
    try {
        storage.saveGameState(fullPath, gameState);
    } catch (const std::runtime_error &err) {
        m_lastError = err.what();
        return false;
    }
    // Convert the time point to a duration in seconds since the Unix epoch
    auto epoch_seconds = std::chrono::duration_cast<std::chrono::seconds>(
        now.time_since_epoch());
    // Get the integer count (the time_t equivalent)
    auto timestamp_int = epoch_seconds.count();
    GameStateMetadata metadata {
        .id = 0,
        .playerName = player.getName(),
        .timestamp = timestamp_int,
        .level = player.getLevel(),
        .fileName = filename
    };
    // Persist the save game metadata in the database
    std::unique_ptr<storage::IGameStateRepository> saveRepo =
        std::make_unique<SQLiteGameStateRepository>(storage::SaveGamePaths::getDatabaseFilePath());
    auto result = saveRepo->save(metadata);
    if (!result.success) {
        m_lastError = saveRepo->getLastError();
        return false;
    }
    // Delete obsolete game state files
    std::for_each(result.obsoleteFilePaths.begin(), result.obsoleteFilePaths.end(), [](auto &filePath) {
        filePath = fs::path(utils::SpecialFolders::getSaveGameDirectory()) / filePath;
    });
    if (!storage.deleteGameStates(result.obsoleteFilePaths)) {
        m_lastError = storage.getLastError();
        return false;
    }
    return true;
}

void GameMapModeController::completeStory(const StoryId &storyId) {
    if (m_completedStoryIds.insert(storyId).second) {
        completedStoryIdsChanged();
    }
}

}  // namespace thewarrior::ui::controllers
