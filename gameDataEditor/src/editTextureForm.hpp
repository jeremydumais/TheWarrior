
#ifndef GAMEDATAEDITOR_SRC_EDITTEXTUREFORM_HPP_
#define GAMEDATAEDITOR_SRC_EDITTEXTUREFORM_HPP_

#include <memory>
#include <string>
#include <vector>
#include "editTextureFormController.hpp"
#include "ui_editTextureForm.h"

class EditTextureForm : public QDialog {
Q_OBJECT

 public:
    EditTextureForm(QWidget *parent,
            const std::string &resourcesPath,
            std::unique_ptr<commoneditor::ui::TextureDTO> originalTexture,
            const std::vector<std::string> &allTextureNames,
            bool isTextureAlreadyUsed = false);
            
    std::unique_ptr<commoneditor::ui::TextureDTO> getTextureInfo() const;

 private:
    Ui::editTextureFormClass ui;
    bool m_isEditMode;
    bool m_isTextureAlreadyUsed;
    commoneditor::ui::EditTextureFormController m_controller;
    void loadExistingItemToForm();
    void refreshTextureImage();
    void revealFirstTile();
    void refreshZoomDisplayValue();
    void onPushButtonOK();
    void onLineEditNameTextChanged(const QString &text);
    void onPushButtonOpenFilenameClick();
    void onSpinBoxTileWidthValueChanged(int value);
    void onSpinBoxTileHeightValueChanged(int value);
    void onHorizontalSliderZoomChanged(int value);
    void onPushButtonGridBlackClick();
    void onPushButtonGridWhiteClick();
};

#endif  // GAMEDATAEDITOR_SRC_EDITTEXTUREFORM_HPP_
