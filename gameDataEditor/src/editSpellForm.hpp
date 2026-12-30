#ifndef EDITSPELLFORM_H
#define EDITSPELLFORM_H

#include <QtWidgets/qdialog.h>
#include <memory>
#include <optional>
#include <string>
#include "ui_editSpellForm.h"

class EditSpellForm : public QDialog
{
Q_OBJECT

public:
	EditSpellForm(QWidget *parent);
	void connectUIActions();

private:
	Ui::editSpellFormClass ui;
    //gamedataeditor::controllers::ManageItemController m_controller;
};

#endif // EDITSPELLFORM_H
