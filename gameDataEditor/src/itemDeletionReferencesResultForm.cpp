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
    ui.tableWidgetItems->setShowGrid(false);
    ui.tableWidgetItems->verticalHeader()->setDefaultSectionSize(40);
    ui.tableWidgetItems->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    ui.tableWidgetItems->setColumnWidth(0, 270);
    ui.tableWidgetItems->setHorizontalHeaderItem(0, new QTableWidgetItem("Map name"));
    ui.tableWidgetItems->setHorizontalHeaderItem(1, new QTableWidgetItem("Source"));
    connect(ui.pushButtonOK, &QPushButton::clicked, this, &ItemDeletionReferencesResultForm::onPushButtonCloseClick);
    refreshItemReferences();
}

void ItemDeletionReferencesResultForm::refreshItemReferences() {
    auto *table = ui.tableWidgetItems;
    table->setSortingEnabled(false);
    table->setRowCount(static_cast<int>(m_itemMapReferences.size()));
    int row = 0;
    for (const auto &reference : m_itemMapReferences) {
        table->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(reference.mapName)));
        table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(reference.source)));
        ++row;
    }
    table->resizeRowsToContents();
    table->setSortingEnabled(true);
    table->sortItems(0, Qt::AscendingOrder);
}

void ItemDeletionReferencesResultForm::onPushButtonCloseClick() {
    close();
}