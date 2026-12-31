#include <SDL2/SDL_timer.h>
#include <string>
#include "glConfirmationDialog.hpp"
#include "glComponentBase.hpp"
#include "glContext.hpp"
#include "glTextService.hpp"
#include "point.hpp"
#include "size.hpp"

using namespace thewarrior::models;

namespace thewarrior::ui::components {

GLConfirmationDialog::GLConfirmationDialog(GLContext &glContext,
                                     Point<float> location,
                                     Size<float> size)
: GLComponentBase(glContext, location, size), m_popup(size) {}

void GLConfirmationDialog::onInitialize(const GLComponentBaseInfo &info) {
    m_popup.initShader(info.shaderProgram);
    m_popup.initialize("", info.resourcesPath, info.textService);
}

bool GLConfirmationDialog::isVisible() const {
    return m_visible;
}

void GLConfirmationDialog::show() {
    m_actionSelected = true;
    m_visible = true;
    generateGLElements();
}

void GLConfirmationDialog::hide() {
    m_visible = false;
}

void GLConfirmationDialog::setMessage(const std::string &message) {
    m_message = message;
    generateGLElements();
}

void GLConfirmationDialog::setOkButtonText(const std::string &buttonText) {
    m_action = buttonText;
    generateGLElements();
}

void GLConfirmationDialog::onGenerateGLElements() {
    if (m_visible) {
        m_popup.prepareDialog(m_message, m_action, true, m_actionSelected);
    }
}

void GLConfirmationDialog::onRender() {
    if (m_visible) {
        m_popup.render();
    }
}

void GLConfirmationDialog::onGameWindowSizeChanged(const Size<> &size) {
    m_popup.gameWindowSizeChanged(size);
}

void GLConfirmationDialog::onButtonLeftPressed() {
    if (m_actionSelected) {
        playMoveSound();
        m_actionSelected = false;
        generateGLElements();
    }
}

void GLConfirmationDialog::onButtonRightPressed() {
    if (!m_actionSelected) {
        playMoveSound();
        m_actionSelected = true;
        generateGLElements();
    }
}

void GLConfirmationDialog::onButtonActionPressed() {
    if (m_actionSelected) {
        hide();
        playClickSound();
        SDL_Delay(200);
        onClosed(ConfirmationDialogResult::OK);
    } else {
        cancelAction();
    }
}

void GLConfirmationDialog::onButtonCancelPressed() {
    cancelAction();
}

void GLConfirmationDialog::cancelAction() {
    hide();
    playBackSound();
    SDL_Delay(200);
}

}  // namespace thewarrior::ui::components
