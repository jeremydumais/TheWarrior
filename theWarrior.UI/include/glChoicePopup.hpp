#pragma once

#include <SDL2/SDL_events.h>
#include <SDL2/SDL_stdinc.h>
#include <memory>
#include <string>
#include <vector>
#include "glObjectService.hpp"
#include "glPopupWindow.hpp"
#include "glTextService.hpp"
#include "glTexture.hpp"
#include "glTextureService.hpp"
#include "inputDevicesState.hpp"
#include "menuSounds.hpp"
#include "size.hpp"
#include <boost/signals2.hpp>
#include <boost/optional.hpp>

namespace thewarrior::ui {

class GLChoicePopup: public GLPopupWindow {
 public:
    GLChoicePopup();
    void initialize(const std::string &resourcePath,
                    std::shared_ptr<GLTextService> textService,
                    std::shared_ptr<InputDevicesState> inputDevicesState,
                    const std::shared_ptr<MenuSounds> &menuSounds);
    // Embedded menus own their layout and reuse the popup's selection and input handling.
    void initializeInput(std::shared_ptr<InputDevicesState> inputDevicesState,
                         const std::shared_ptr<MenuSounds> &menuSounds);
    void prepareChoices(const std::vector<std::string> &choices);
    size_t selectedIndex() const { return m_menuCursorPosition; }
    const std::vector<std::string> &choices() const { return m_choices; }
    void preparePopup(std::vector<std::string> choices,
                      const std::string &title = "",
                      const std::string &prompt = "");
    void update();
    void generateGLElements();
    void gameWindowSizeChanged(const thewarrior::models::Size<> &size);
    void setPrompt(const std::string &prompt);
    void setBackChoice(boost::optional<size_t> choice);
    boost::signals2::signal<void(size_t choice)> m_choiceClicked;
    boost::signals2::signal<void()> m_cancelClicked;

 private:
    std::shared_ptr<InputDevicesState> m_inputDevicesState = nullptr;
    std::shared_ptr<MenuSounds> m_menuSounds;
    boost::optional<size_t> m_backChoice;
    size_t m_menuCursorPosition = 0;
    std::string m_prompt;
    std::vector<std::string> m_choices;
    Uint64 lastMoveUpTicks = 0;
    Uint64 lastMoveDownTicks = 0;
    void moveUpPressed();
    void moveDownPressed();
    void actionButtonPressed();
};

}  // namespace thewarrior::ui
