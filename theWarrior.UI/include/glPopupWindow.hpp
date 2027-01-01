#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>
#include "glColor.hpp"
#include "glFormService.hpp"
#include "glObjectService.hpp"
#include "glShaderProgram.hpp"
#include "glTextService.hpp"
#include "glTexture.hpp"
#include "glTextureService.hpp"
#include "IShaderService.hpp"
#include "point.hpp"
#include "size.hpp"
#include "texture.hpp"
#include <boost/signals2.hpp>

namespace thewarrior::ui {

class GLPopupWindow : public IShaderService {
 public:
    explicit GLPopupWindow(thewarrior::models::Size<float> size);
    ~GLPopupWindow() override;
    const std::string &getLastError() const;
    const thewarrior::models::Point<float> &getWindowLocation() const;
    const thewarrior::models::Size<float> &getWindowSize() const;
    thewarrior::models::Point<float> getWindowCenter() const;
    bool initShader(const std::string &vertexShaderFileName,
                    const std::string &fragmentShaderFileName) override;
    void initShader(const std::shared_ptr<GLShaderProgram> shaderProgram) override;
    void initialize(const std::string &title,
                    const std::string &resourcePath,
                    std::shared_ptr<GLTextService> textService);
    void initialize(const std::string &title,
                    const std::shared_ptr<GLTexture> texture,
                    std::shared_ptr<GLTextService> textService);
    void prepareDialog(const std::string &message, const std::string &action, bool showCancel, bool actionSelected);
    void setTitle(const std::string &title);
    void generateGLElements();
    void render();
    void gameWindowSizeChanged(const thewarrior::models::Size<> &size);
    void setTextureBeginId(int value);
    void setFillCenter(bool value);
    void setWindowSize(thewarrior::models::Size<float> size);
    boost::signals2::signal<void()> onCloseEvent;

 protected:
    enum PanelColor { Navy, Ink, Gold, Divider, Highlight, Health, Magic };
    float m_scale = 1.0F;
    GLTexture m_palette{thewarrior::models::Texture({"palette", "palette", 7, 1, 1, 1}), 0};
    void initializePalette();
    void frame(float width, float height);
    void choiceRow(const std::string &caption, float x, float y, float width, bool selected);
    void rectangle(float x, float y, float width, float height, PanelColor color);
    void label(std::string text, float x, float y, float width, float scale,
               GLColor color = GLColor::White, float alignment = 0.0F);
    std::string m_lastError;
    std::string m_resourcesPath;
    thewarrior::models::Point<float> m_windowLocation;
    thewarrior::models::Size<float> m_windowSize;
    thewarrior::models::Point<float> m_windowCenter;
    thewarrior::models::Size<float> m_screenSize;
    std::shared_ptr<GLShaderProgram> m_shaderProgram;
    std::shared_ptr<GLFormService> m_glFormService;
    std::shared_ptr<GLTextService> m_textService;
    GLTextureService m_textureService;
    GLTexture m_windowGLTexture;
    std::shared_ptr<GLTexture> m_texture;
    GLObject m_glwindow;
    GLTextObject m_glTitle;
    std::vector<GLObject> m_windowObjects;
    std::vector<GLObject> m_windowBackgrounds;
    std::vector<GLObject> m_windowTitleObjects;
    int m_textureBeginId;
    bool m_fillCenter;
    std::vector<GLObject> m_glObjects;
    std::vector<GLTextObject> m_glTextObjects;
    static void freeGLObjects(std::vector<GLObject> &objects);
    static void freeGLObjects(std::map<std::string, GLObject> &objects);
    void generateQuad(std::vector<GLObject> &objects,
                      thewarrior::models::Point<float> location,
                      thewarrior::models::Size<float> size,
                      const thewarrior::models::Texture *texture,
                      int textureId,
                      GLuint textureGLId = 0);
    void generateBoxQuad(std::vector<GLObject> &objects,
                         thewarrior::models::Point<float> location,
                         thewarrior::models::Size<float> size,
                         const thewarrior::models::Texture *texture,
                         int textureBeginId,
                         GLuint textureGLId = 0,
                         float blockSize = 32.0F);
    void generateTitleBox();
    void addWindowPanel(thewarrior::models::Point<float> location,
                        thewarrior::models::Size<float> size,
                        int textureBeginId);
    void addTextObject(GLTextObject textObject);
    void addXCenteredTextObject(GLTextObject textObject, float x, float width);
    void addXCenteredTwoColumnsLabels(const std::string &label,
                                      const std::string &value,
                                      float yPosition,
                                      float scale,
                                      float x,
                                      float width,
                                      GLColor colorLabel = GLColor::White,
                                      GLColor colorValue = GLColor::White);
    GLTexture *getTexturePtr();
    bool isTitleDisplayed() const;
};

class GLSheetWindow : public GLPopupWindow {
 protected:
    static constexpr float sheetWidth = 900;
    static constexpr float sheetHeight = 640;

    GLSheetWindow();
    void initializeSheet(const std::string &resourcePath, std::shared_ptr<GLTextService> textService);
    bool resizeSheet(const thewarrior::models::Size<> &size);
    void beginSheet(const std::string &title);
};

}  // namespace thewarrior::ui
