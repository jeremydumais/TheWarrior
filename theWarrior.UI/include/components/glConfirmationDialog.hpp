#pragma once

#include <string>
#include <boost/signals2.hpp>
#include "glComponentBase.hpp"
#include "glContext.hpp"
#include "glPopupWindow.hpp"
#include "point.hpp"
#include "size.hpp"

namespace thewarrior::ui::components {

enum class ConfirmationDialogResult {
    OK,
    Cancel
};

class GLConfirmationDialog : public GLComponentBase {
 public:
    explicit GLConfirmationDialog(GLContext &glContext,
                               thewarrior::models::Point<float> location,
                               thewarrior::models::Size<float> size);
    ~GLConfirmationDialog() override = default;
    bool isVisible() const;
    void show();
    void hide();
    void setMessage(const std::string &message);
    void setOkButtonText(const std::string &buttonText);
    boost::signals2::signal<void(ConfirmationDialogResult)> onClosed;

 protected:
    GLPopupWindow m_popup;
    std::string m_message;
    bool m_visible = false;
    std::string m_action = "OK";
    bool m_actionSelected = true;
    void onInitialize(const GLComponentBaseInfo &info) override;
    void onGenerateGLElements() override;
    void onRender() override;
    void onGameWindowSizeChanged(const thewarrior::models::Size<> &size) override;
    void onButtonLeftPressed() override;
    void onButtonRightPressed() override;
    void onButtonActionPressed() override;
    void onButtonCancelPressed() override;
    void cancelAction();
};

}  // namespace thewarrior::ui::components
