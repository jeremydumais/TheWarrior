#ifndef EDITSPELLFORM_H
#define EDITSPELLFORM_H

#include <QtWidgets/qdialog.h>
#include <memory>
#include <optional>
#include <string>
#include "manageSpellController.hpp"
#include "textureContainer.hpp"
#include "textureSelectionInfo.hpp"
#include "ui_editSpellForm.h"

class EditSpellForm : public QDialog
{
Q_OBJECT

public:
	EditSpellForm(QWidget *parent,
				  const std::string &resourcesPath,
                  std::shared_ptr<thewarrior::models::SpellStore> spellStore,
                  std::optional<std::string> spellIdToEdit);
	void connectUIActions();

private:
	Ui::editSpellFormClass ui;
    gamedataeditor::controllers::ManageSpellController m_controller;
	bool loadExistingSpellToForm();
    void onPushButtonCancelClick();
    void onPushButtonOKClick();
    void onPushButtonTexturePickerClick();
	std::optional<TextureSelectionInfo> showTexturePicker(const TextureSelectionInfo &info,
                                                          const thewarrior::models::TextureContainer &textureContainer);
};

#endif // EDITSPELLFORM_H
