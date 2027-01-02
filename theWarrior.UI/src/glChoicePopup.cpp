#include <algorithm>
#include <memory>
#include <string>
#include "glChoicePopup.hpp"
#include "size.hpp"

using namespace thewarrior::models;

namespace thewarrior::ui {

constexpr float MinimumPopupWidth = 340.0F;
constexpr float ChoiceHorizontalPadding = 110.0F;
constexpr float TitleHorizontalPadding = 70.0F;
constexpr float PromptHorizontalPadding = 70.0F;
constexpr float PromptVerticalSpace = 54.0F;

constexpr float PromptScale = 0.43F;

GLChoicePopup::GLChoicePopup() : GLPopupWindow({300.0F, 600.0F}) {}

void GLChoicePopup::initialize(const std::string &resourcePath,
                               std::shared_ptr<GLTextService> textService,
                               std::shared_ptr<InputDevicesState> inputDevicesState,
                               const std::shared_ptr<MenuSounds> &menuSounds) {
    GLPopupWindow::initialize("", resourcePath, textService);
    initializeInput(inputDevicesState, menuSounds);
}

void GLChoicePopup::initializeInput(std::shared_ptr<InputDevicesState> inputDevicesState,
                                    const std::shared_ptr<MenuSounds> &menuSounds) {
    m_inputDevicesState = inputDevicesState;
    m_menuSounds = menuSounds;
}

void GLChoicePopup::prepareChoices(const std::vector<std::string> &choices) {
    m_choices = choices;
    m_menuCursorPosition = 0;
    m_backChoice = boost::none;
}

void GLChoicePopup::preparePopup(std::vector<std::string> choices,
                                 const std::string &title,
                                 const std::string &prompt) {
    setTitle(title);
    setPrompt(prompt);
    prepareChoices(choices);

    float popupWidth = MinimumPopupWidth;
    for (const auto &choice : m_choices) {
        const auto choiceSize = m_textService->getTextSize(choice, 0.38F);
        popupWidth = std::max(popupWidth, choiceSize.width() + ChoiceHorizontalPadding);
    }
    if (isTitleDisplayed()) {
        const auto titleSize = m_textService->getTextSize(title, m_glTitle.scale);
        popupWidth = std::max(popupWidth, titleSize.width() + TitleHorizontalPadding);
    }
    if (!m_prompt.empty()) {
        const auto promptSize = m_textService->getTextSize(m_prompt, PromptScale);
        popupWidth = std::max(popupWidth, promptSize.width() + PromptHorizontalPadding);
    }

    const float top = isTitleDisplayed() ? 65.0F : 24.0F;
    const float promptSpace = m_prompt.empty() ? 0.0F : PromptVerticalSpace;
    m_windowSize.setWidth(popupWidth);
    m_windowSize.setHeight(top + promptSpace + 52 * static_cast<float>(choices.size()) + 17);
    // Since the height of the windows is dynamic, we need to recalculate the windows location on screen.
    GLPopupWindow::gameWindowSizeChanged({static_cast<int>(m_screenSize.width()), static_cast<int>(m_screenSize.height())});
}

void GLChoicePopup::update() {
    const Uint64 MS_BETWEEN_SELECTION_CHANGE = 110;
    auto inputUpTicks = m_inputDevicesState->getUpPressedTicks();
    if (m_inputDevicesState->getUpPressed() &&
        inputUpTicks.has_value() &&
        (inputUpTicks.value() - lastMoveUpTicks) > MS_BETWEEN_SELECTION_CHANGE) {
        moveUpPressed();
        lastMoveUpTicks = inputUpTicks.value();
        return;
    } else if (!m_inputDevicesState->getUpPressed()) {
        lastMoveUpTicks = 0;
    }

    auto inputDownTicks = m_inputDevicesState->getDownPressedTicks();
    if (m_inputDevicesState->getDownPressed() &&
        inputDownTicks.has_value() &&
        (inputDownTicks.value() - lastMoveDownTicks) > MS_BETWEEN_SELECTION_CHANGE) {
        moveDownPressed();
        lastMoveDownTicks = inputDownTicks.value();
        return;
    } else if (!m_inputDevicesState->getDownPressed()) {
        lastMoveDownTicks = 0;
    }

    if (m_inputDevicesState->getButtonAState() == InputElementState::Released) {
        actionButtonPressed();
    } else if (m_inputDevicesState->getButtonBState() == InputElementState::Released) {
        m_menuSounds->playBack();
        m_cancelClicked();
    }
}

void GLChoicePopup::generateGLElements() {
    GLPopupWindow::generateGLElements();
    const float width = m_windowSize.width();
    float y = isTitleDisplayed() ? 65.0F : 24.0F;
    if (!m_prompt.empty()) {
        label(m_prompt, 24, y + 30, width - 48, PromptScale, White, 0.5F);
        y += PromptVerticalSpace;
    }
    for (size_t i = 0; i < m_choices.size(); ++i) {
        choiceRow(m_choices[i], 24, y, width - 48, i == m_menuCursorPosition);
        y += 52;
    }
}

void GLChoicePopup::gameWindowSizeChanged(const Size<> &size) {
    GLPopupWindow::gameWindowSizeChanged(size);
    generateGLElements();
}

void GLChoicePopup::setPrompt(const std::string &prompt) {
    m_prompt = prompt;
}

void GLChoicePopup::moveUpPressed() {
    if (m_menuCursorPosition > 0) {
        m_menuCursorPosition--;
        m_menuSounds->playMove();
        if (m_textService) {
            generateGLElements();
        }
    }
}

void GLChoicePopup::moveDownPressed() {
    if (m_menuCursorPosition + 1 < m_choices.size()) {
        m_menuCursorPosition++;
        m_menuSounds->playMove();
        if (m_textService) {
            generateGLElements();
        }
    }
}

void GLChoicePopup::actionButtonPressed() {
    if (m_menuCursorPosition >= m_choices.size()) {
        return;
    }
    if (m_backChoice && *m_backChoice == m_menuCursorPosition) {
        m_menuSounds->playBack();
    } else {
        m_menuSounds->playClick();
    }
    m_choiceClicked(m_menuCursorPosition);
}

void GLChoicePopup::setBackChoice(boost::optional<size_t> choice) {
    m_backChoice = choice;
}

}  // namespace thewarrior::ui
