
#ifndef MAPEDITOR_SRC_INVENTORYITEMPICKERFORM_HPP_
#define MAPEDITOR_SRC_INVENTORYITEMPICKERFORM_HPP_

#include "qicon.h"
#include <memory>
#include <optional>
#include <set>
#include <string>
#include "inventoryItemPickerFormController.hpp"
#include "gameData.hpp"
#include "itemType.hpp"
#include "ui_inventoryItemPickerForm.h"
#include "types.hpp"

class InventoryItemPickerForm : public QDialog {
Q_OBJECT

 public:
    InventoryItemPickerForm(QWidget *parent,
                                 const std::shared_ptr<thewarrior::models::GameData> &gameData,
                                 const std::string &resourcesPath,
                                 std::set<thewarrior::models::ItemType> allowedItemTypes);
    std::string getResult() const;

 private:
    Ui::inventoryItemPickerFormClass ui;
    mapeditor::controllers::InventoryItemPickerFormController m_controller;
    std::string m_result;
    void initializeCategoriesTableControl();
    void initializeItemsTableControl();
    void connectUIActions();
    void refreshCategoriesTable();
    void refreshItemsTable();
    void onTableWidgetItemCategoriesSelectionChanged();
    void onPushButtonOKClick();
    std::optional<std::string> getSelectedItemId() const;
    static QIcon getCategoryIcon(const std::string &categoryName);
};

#endif  // MAPEDITOR_SRC_INVENTORYITEMPICKERFORM_HPP_
