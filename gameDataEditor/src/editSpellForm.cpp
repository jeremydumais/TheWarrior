#include "editSpellForm.hpp"

EditSpellForm::EditSpellForm(QWidget *parent)
    : ui(Ui::editSpellFormClass()) {
    ui.setupUi(this);
    setWindowIcon(QIcon(":/GameDataEditor Icon.png"));

    connectUIActions();
}

void EditSpellForm::connectUIActions() {
}
