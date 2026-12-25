
#ifndef GAMEDATAEDITOR_SRC_ITEMDELETIONREFERENCESRESULTFORM_HPP_
#define GAMEDATAEDITOR_SRC_ITEMDELETIONREFERENCESRESULTFORM_HPP_

#include "ui_itemDeletionReferencesResultForm.h"
#include "mainController.hpp"

class ItemDeletionReferencesResultForm : public QDialog {
Q_OBJECT

 public:
    ItemDeletionReferencesResultForm(QWidget *parent,
      const std::vector<gamedataeditor::controllers::ItemMapReference> &itemMapReferences);
    ~ItemDeletionReferencesResultForm() override = default;
    void refreshItemReferences();

 private:
    Ui::itemDeletionReferencesResultFormClass ui;
    const std::vector<gamedataeditor::controllers::ItemMapReference> &m_itemMapReferences;
    void onPushButtonCloseClick();
};

#endif  // GAMEDATAEDITOR_SRC_ITEMDELETIONREFERENCESRESULTFORM_HPP_
