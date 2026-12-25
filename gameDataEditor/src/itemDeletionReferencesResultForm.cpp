#include "itemDeletionReferencesResultForm.hpp"
#include <fmt/format.h>
#include <mainController.hpp>

using gamedataeditor::controllers::ItemMapReference;

ItemDeletionReferencesResultForm::ItemDeletionReferencesResultForm(QWidget *parent,
                                                                   const std::vector<ItemMapReference> &itemMapReferences)
: QDialog(parent),
  ui(Ui::itemDeletionReferencesResultFormClass()),
  m_itemMapReferences(itemMapReferences) {
    ui.setupUi(this);
    setWindowIcon(QIcon(":/GameDataEditor Icon.png"));
    ui.tableWidgetItems->setHorizontalHeaderItem(0, new QTableWidgetItem("Map Name"));
    ui.tableWidgetItems->setHorizontalHeaderItem(1, new QTableWidgetItem("Source"));
    connect(ui.pushButtonOK, &QPushButton::clicked, this, &ItemDeletionReferencesResultForm::onPushButtonCloseClick);
    refreshItemReferences();
}

void ItemDeletionReferencesResultForm::refreshItemReferences() {
    ui.tableWidgetItems->model()->removeRows(0, ui.tableWidgetItems->rowCount());
    int index = 0;
    for (const auto &item : m_itemMapReferences) {
        ui.tableWidgetItems->insertRow(index);
        auto *idItem = new QTableWidgetItem(item.mapName.c_str());
        if (idItem != nullptr) {
            ui.tableWidgetItems->setItem(index, 0, new QTableWidgetItem(item.mapName.c_str()));
            ui.tableWidgetItems->setItem(index, 1, new QTableWidgetItem(item.source.c_str()));
            ui.tableWidgetItems->setColumnWidth(0, 300);
        }
        index++;
    }
}

void ItemDeletionReferencesResultForm::onPushButtonCloseClick() {
    close();
}