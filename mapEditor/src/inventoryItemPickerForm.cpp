#include <qicon.h>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <utility>
#include "inventoryItemPickerForm.hpp"
#include "errorMessage.hpp"
#include "gameData.hpp"

using commoneditor::ui::ErrorMessage;
using thewarrior::models::ItemType;

InventoryItemPickerForm::InventoryItemPickerForm(QWidget *parent,
                                 const std::shared_ptr<thewarrior::models::GameData> &gameData,
                                 const std::string &resourcesPath,
                                 std::set<ItemType> allowedItemTypes)
: QDialog(parent),
ui(Ui::inventoryItemPickerFormClass()),
m_controller(gameData, resourcesPath, std::move(allowedItemTypes)) {
    ui.setupUi(this);
    setWindowIcon(QIcon(":/MapEditor Icon.png"));
    this->setFixedSize(this->geometry().size());
    initializeCategoriesTableControl();
    initializeItemsTableControl();
    connectUIActions();
    refreshCategoriesTable();
}

std::string InventoryItemPickerForm::getResult() const {
    return m_result;
}

void InventoryItemPickerForm::initializeCategoriesTableControl() {
    ui.tableWidgetItemCategories->setFixedWidth(300);
    ui.tableWidgetItemCategories->setHorizontalHeaderItem(0, new QTableWidgetItem("Categories"));
}

void InventoryItemPickerForm::initializeItemsTableControl() {
    ui.tableWidgetItems->setHorizontalHeaderItem(0, new QTableWidgetItem("Id"));
    ui.tableWidgetItems->setHorizontalHeaderItem(1, new QTableWidgetItem("Name"));
    ui.tableWidgetItems->setHorizontalHeaderItem(2, new QTableWidgetItem("Description"));
    ui.tableWidgetItems->setColumnWidth(1, 200);
}

void InventoryItemPickerForm::connectUIActions() {
    connect(ui.pushButtonOK, &QPushButton::clicked, this, &InventoryItemPickerForm::onPushButtonOKClick);
    connect(ui.pushButtonCancel, &QPushButton::clicked, this, &InventoryItemPickerForm::reject);
    connect(ui.tableWidgetItemCategories->selectionModel(), &QItemSelectionModel::selectionChanged, this, &InventoryItemPickerForm::onTableWidgetItemCategoriesSelectionChanged);
    connect(ui.tableWidgetItems, &QTableWidget::itemDoubleClicked, this, &InventoryItemPickerForm::onPushButtonOKClick);
}

void InventoryItemPickerForm::refreshCategoriesTable() {
    // Get the selected category
    std::string selectedCategory;
    auto currentCategoryItems = ui.tableWidgetItemCategories->selectedItems();
    if (currentCategoryItems.length() == 1) {
        selectedCategory = currentCategoryItems[0]->text().toStdString();
    }
    // Clear and regenerate the category list
    ui.tableWidgetItemCategories->model()->removeRows(0, ui.tableWidgetItemCategories->rowCount());
    int index = 0;
    for (const std::string &category : m_controller.getItemCategories()) {
        ui.tableWidgetItemCategories->insertRow(index);
        auto *categoryRow = new QTableWidgetItem(category.c_str());
        categoryRow->setIcon(getCategoryIcon(category));
        auto font = categoryRow->font();
        font.setPointSize(16);
        categoryRow->setFont(font);
        ui.tableWidgetItemCategories->setItem(index, 0, categoryRow);
        if (category == selectedCategory) {
            categoryRow->setSelected(true);
        }
        index++;
    }
}

void InventoryItemPickerForm::refreshItemsTable() {
    ui.tableWidgetItems->model()->removeRows(0, ui.tableWidgetItems->rowCount());
    auto currentItemCategorySelections = ui.tableWidgetItemCategories->selectionModel()->selectedRows();
    if (currentItemCategorySelections.length() == 1) {
        auto selectedItemCategory = currentItemCategorySelections[0].data().toString().toStdString();
        auto itemsToDisplay = m_controller.getItemsFromCategory(selectedItemCategory);
        std::vector<std::string> itemIds;
        std::ranges::transform(itemsToDisplay,
                std::back_inserter(itemIds),
                [](const mapeditor::controllers::InventoryItemPickerFormController::ItemListDisplay &itemDisplay) -> std::string { return itemDisplay.id; });
        auto itemIdsWithIcon = m_controller.getIconsFromItemIds(itemIds, m_controller.getResourcesPath());
        int index = 0;
        for (const auto &item : itemsToDisplay) {
            ui.tableWidgetItems->insertRow(index);
            auto *idItem = new QTableWidgetItem(item.id.c_str());
            if (itemIdsWithIcon.contains(item.id)) {
                idItem->setIcon(itemIdsWithIcon[item.id]);
            }
            ui.tableWidgetItems->setItem(index, 0, idItem);
            ui.tableWidgetItems->setItem(index, 1, new QTableWidgetItem(item.name.c_str()));
            ui.tableWidgetItems->setItem(index, 2, new QTableWidgetItem(item.description.c_str()));
            index++;
        }
    }
}

void InventoryItemPickerForm::onTableWidgetItemCategoriesSelectionChanged() {
    refreshItemsTable();
}

void InventoryItemPickerForm::onPushButtonOKClick() {
    auto itemId = getSelectedItemId();
    if (!itemId.has_value()) {
        ErrorMessage::show("You must select an item from the list");
        return;
    }
    m_result = itemId.value();
    accept();
}

std::optional<std::string> InventoryItemPickerForm::getSelectedItemId() const {
    auto selectedRows = ui.tableWidgetItems->selectionModel()->selectedRows();
    if (selectedRows.count() == 1) {
        return selectedRows[0].data().toString().toStdString();
    }
    return std::nullopt;
}

QIcon InventoryItemPickerForm::getCategoryIcon(const std::string &categoryName) {
    if (categoryName == "Weapon") {
        return QIcon(":/sword.png");
    }
    if (categoryName == "Armor") {
        return QIcon(":/shield.png");
    } 
    if (categoryName == "StatsItem") {
        return QIcon(":/statsitem.png");
    } 
    return QIcon(":/item.png");
}

