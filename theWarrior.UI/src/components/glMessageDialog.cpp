#include <SDL2/SDL_timer.h>
#include <string>
#include "glMessageDialog.hpp"
#include "glComponentBase.hpp"
#include "glContext.hpp"
#include "glTextService.hpp"
#include "point.hpp"
#include "size.hpp"

using namespace thewarrior::models;

namespace thewarrior::ui::components {

GLMessageDialog::GLMessageDialog(GLContext &glContext,
                                     Point<float> location,
                                     Size<float> size)
: GLComponentBase(glContext, location, size), m_popup(size) {}

void GLMessageDialog::onInitialize(const GLComponentBaseInfo &info) {
    m_popup.initShader(info.shaderProgram);
    m_popup.initialize("", info.resourcesPath, info.textService);
}

bool GLMessageDialog::isVisible() const {
    return m_visible;
}

void GLMessageDialog::show() {
    m_visible = true;
    generateGLElements();
}

void GLMessageDialog::hide() {
    m_visible = false;
}

void GLMessageDialog::setMessage(const std::string &message) {
    m_message = message;
    generateGLElements();
}

void GLMessageDialog::onGenerateGLElements() {
    if (m_visible) {
        m_popup.prepareDialog(m_message, "OK", false, true);
    }
}

void GLMessageDialog::onRender() {
    if (m_visible) {
        m_popup.render();
    }
}

void GLMessageDialog::onGameWindowSizeChanged(const Size<> &size) {
    m_popup.gameWindowSizeChanged(size);
}

void GLMessageDialog::onButtonActionPressed() {
    hide();
    playClickSound();
    SDL_Delay(200);
    onClosed();
}

void GLMessageDialog::onButtonCancelPressed() {
    hide();
    playBackSound();
    SDL_Delay(200);
    onClosed();
}

}  // namespace thewarrior::ui::components
