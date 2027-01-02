#pragma once

#include <SDL2/SDL_mixer.h>
#include <iostream>
#include <memory>
#include <string>

namespace thewarrior::ui {

class MenuSounds {
 public:
    bool initialize(const std::string &resourcePath) {
        m_move = load(resourcePath, "menu_move.wav");
        if (m_move == nullptr) {
            m_lastError = "Unable to load the sound file menu_move.wav";
            return false;
        }

        m_click = load(resourcePath, "menu_click.wav");
        if (m_click == nullptr) {
            m_lastError = "Unable to load the sound file menu_click.wav";
            return false;
        }

        m_clickDisable = load(resourcePath, "menu_click_disable.wav");
        if (m_clickDisable == nullptr) {
            m_lastError = "Unable to load the sound file menu_click_disable.wav";
            return false;
        }

        m_back = load(resourcePath, "menu_back.wav");
        if (m_back == nullptr) {
            m_lastError = "Unable to load the sound file menu_back.wav";
            return false;
        }
        return true;
    }

    void playMove() const { play(m_move); }
    void playClick() const { play(m_click); }
    void playClickDisable() const { play(m_clickDisable); }
    void playBack() const { play(m_back); }

    const std::string &getLastError() { return m_lastError; }

 private:
    std::string m_lastError;
    std::shared_ptr<Mix_Chunk> m_move;
    std::shared_ptr<Mix_Chunk> m_click;
    std::shared_ptr<Mix_Chunk> m_clickDisable;
    std::shared_ptr<Mix_Chunk> m_back;

    static std::shared_ptr<Mix_Chunk> load(const std::string &resourcePath,
                                         const std::string &filename) {
        auto sound = std::shared_ptr<Mix_Chunk>(
            Mix_LoadWAV((resourcePath + "/sounds/" + filename).c_str()), Mix_FreeChunk);
        if (!sound) {
            std::cerr << "Mix_LoadWAV error (" << filename << "): " << Mix_GetError() << '\n';
        }
        return sound;
    }

    static void play(const std::shared_ptr<Mix_Chunk> &sound) {
        if (sound) {
            Mix_PlayChannel(-1, sound.get(), 0);
        }
    }
};

}  // namespace thewarrior::ui
