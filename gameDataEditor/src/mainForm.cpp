 #include <libgen.h>  // dirname
#include <linux/limits.h>  // PATH_MAX
#include <unistd.h>  // readlink
#include <fmt/format.h>
#include <QtCore/qfile.h>
#include <QtWidgets/QFileDialog>
#include <QtWidgets/QMessageBox>
#include <QCloseEvent>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QComboBox>
#include <QPlainTextEdit>
#include <QCheckBox>
#include <stdexcept>
#include <QTabBar>
#include <QShortcut>
#include <QTextDocument>
#include <algorithm>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>
#include <boost/filesystem.hpp>
#include "aboutBoxForm.hpp"
#include "addItemChooserForm.hpp"
#include "configurationManager.hpp"
#include "constants.hpp"
#include "editArmorItemForm.hpp"
#include "editItemForm.hpp"
#include "editSpellForm.hpp"
#include "editStatsItemForm.hpp"
#include "editWeaponItemForm.hpp"
#include "errorMessage.hpp"
#include "itemType.hpp"
#include "itemDeletionReferencesResultForm.hpp"
#include "mainForm.hpp"
#include "texturePickerController.hpp"
#include "manageTexturesForm.hpp"
#include "specialFolders.hpp"

using commoneditor::ui::ErrorMessage;
using gamedataeditor::controllers::MainController;
using gamedataeditor::controllers::ItemListDisplay;
using thewarrior::models::ItemType;
using thewarrior::storage::ConfigurationManager;
using thewarrior::utils::SpecialFolders;
using thewarrior::models::Spell;
using thewarrior::models::SpellCreationInfo;
using thewarrior::models::SpellEffectType;
using thewarrior::models::SpellUsageContext;

const std::string MainForm::THEME_PATH {"Display.Theme"};
const QStringList effectNames {"Direct damage", "HP restoration", "Temporary defense"};

QString effectName(SpellEffectType type) {
    return effectNames.value(static_cast<int>(type), "Unknown effect");
}

MainForm::MainForm(QWidget *parent, const std::string &resourcesPath, const std::string &configFolder)
    : QMainWindow(parent),
    ui(Ui::MainForm()),
    m_functionAfterShownCalled(false),
    m_userConfigFolder(configFolder),
    m_resourcesPath(resourcesPath) {
    ui.setupUi(this);

    // Check if the user configuration folder exist
    if (m_userConfigFolder.empty()) {
        m_userConfigFolder = SpecialFolders::getAppConfigDirectory(fmt::format("{0}/{1}",
                                                                           ORGANIZATIONNAME,
                                                                           APPLICATIONNAME));
    }
    if (!boost::filesystem::exists(m_userConfigFolder)) {
        if (!boost::filesystem::create_directory(m_userConfigFolder)) {
            ErrorMessage::show(fmt::format("Unable to create the folder {0}", m_userConfigFolder), "");
            exit(1);
        }
    }
    // Check if the configuration file exist
    const auto filepath = (std::filesystem::path(m_userConfigFolder) / "config.json").string();
    ConfigurationManager configManager(filepath);
    if (!configManager.fileExists()) {
        // Try to create a default configuration
        if (!configManager.save()) {
            ErrorMessage::show("An error occurred while creation a default the configuration file.",
                    configManager.getLastError());
        }
    }
    // Load the config file
    if (configManager.load()) {
        setAppStylesheet(configManager.getStringValue(MainForm::THEME_PATH));
    } else {
        ErrorMessage::show("An error occurred while loading the configuration file.", configManager.getLastError());
    }

    m_controller.setResourcesPath(getResourcesPath());
    if (!m_controller.loadOrCreateGameData()) {
        ErrorMessage::show("Unable to open the game data file. Error: ", m_controller.getLastError());
        exit(1);
    }

    initializeCategoriesTableControl();
    initializeItemsTableControl(std::nullopt);
    initializeSpells();
    connectUIActions();
    refreshCategoriesTable();
    refreshItemsTable();
    refreshSpells();
    refreshWindowTitle();
}

void MainForm::initializeCategoriesTableControl() {
    ui.gridLayout->setContentsMargins(10, 10, 10, 0);
    ui.itemsLayout->setContentsMargins(4, 0, 0, 0);
    ui.tabWidgetSections->tabBar()->hide();
    ui.tabWidgetSections->setDocumentMode(true);
    ui.sidebar->setFixedWidth(192);
    const QStringList icons{"◆", "✦", "☷", "⚑"};
    for (int i = 0; i < ui.tabWidgetSections->count(); ++i) {
        auto *section = new QListWidgetItem(icons.at(i) + "   " + ui.tabWidgetSections->tabText(i), ui.sections);
        section->setSizeHint(QSize(0, 42));
    }
    ui.sections->setFixedHeight(42 * ui.sections->count() + 6);
    ui.sections->setCurrentRow(0);
    ui.saveButton->setIcon(ui.action_Save->icon());
    ui.tableWidgetItemCategories->horizontalHeader()->hide();
    for (auto *table : {ui.tableWidgetItemCategories, ui.tableWidgetItems}) {
        table->setShowGrid(false);
        table->setFont(font());
        table->verticalHeader()->setDefaultSectionSize(43);
        table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    }
    ui.tableWidgetItems->setIconSize(QSize(32, 32));
    ui.tableWidgetItems->sortItems(0, Qt::AscendingOrder);
    ui.splitter->setHandleWidth(10);
    ui.splitter->setStretchFactor(0, 1);
    ui.splitter->setSizes({780, 285});
    ui.splitter->setCollapsible(0, false);
    ui.itemPreview->document()->setDocumentMargin(16);
    auto heading = font();
    heading.setPointSize(15);
    heading.setBold(true);
    ui.categoryTitle->setFont(heading);
    ui.categoryTitle->setMinimumWidth(ui.categoryTitle->fontMetrics().horizontalAdvance("Stats Item") + 8);
    ui.categoryTitle->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Preferred);
    ui.actionLayout->setStretch(1, 1);
    ui.searchItems->setMinimumWidth(100);
    ui.tableWidgetItems->horizontalHeader()->setStretchLastSection(false);
    ui.tableWidgetItems->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    ui.tableWidgetItems->horizontalHeader()->setMinimumSectionSize(72);
    ui.tableWidgetItems->setColumnWidth(0, 140);
}

void MainForm::initializeItemsTableControl(std::optional<ItemType> itemType) {
    ui.tableWidgetItems->setColumnCount(5);
    ui.tableWidgetItems->setHorizontalHeaderItem(0, new QTableWidgetItem("ID"));
    ui.tableWidgetItems->setHorizontalHeaderItem(1, new QTableWidgetItem("Name"));
    ui.tableWidgetItems->setHorizontalHeaderItem(2, new QTableWidgetItem("Buy"));
    ui.tableWidgetItems->setHorizontalHeaderItem(3, new QTableWidgetItem("Sell"));
    ui.tableWidgetItems->setColumnWidth(2, 70);
    ui.tableWidgetItems->setColumnWidth(3, 70);
    if (itemType == ItemType::Weapon) {
        ui.tableWidgetItems->setColumnCount(7);
        ui.tableWidgetItems->setHorizontalHeaderItem(4, new QTableWidgetItem("Body part"));
        ui.tableWidgetItems->setHorizontalHeaderItem(5, new QTableWidgetItem("Attack Gain"));
        ui.tableWidgetItems->setHorizontalHeaderItem(6, new QTableWidgetItem("Description"));
        ui.tableWidgetItems->setColumnWidth(4, 120);
        ui.tableWidgetItems->setColumnWidth(5, 120);
    } else if (itemType == ItemType::Armor) {
        ui.tableWidgetItems->setColumnCount(7);
        ui.tableWidgetItems->setHorizontalHeaderItem(4, new QTableWidgetItem("Body part"));
        ui.tableWidgetItems->setHorizontalHeaderItem(5, new QTableWidgetItem("Defense Gain"));
        ui.tableWidgetItems->setHorizontalHeaderItem(6, new QTableWidgetItem("Description"));
        ui.tableWidgetItems->setColumnWidth(4, 120);
        ui.tableWidgetItems->setColumnWidth(5, 120);
    } else if (itemType == ItemType::StatsItem) {
        ui.tableWidgetItems->setColumnCount(9);
        ui.tableWidgetItems->setHorizontalHeaderItem(4, new QTableWidgetItem("Stats changing"));
        ui.tableWidgetItems->setHorizontalHeaderItem(5, new QTableWidgetItem("Gain"));
        ui.tableWidgetItems->setHorizontalHeaderItem(6, new QTableWidgetItem("Limit one applied"));
        ui.tableWidgetItems->setHorizontalHeaderItem(7, new QTableWidgetItem("Duration in turn"));
        ui.tableWidgetItems->setHorizontalHeaderItem(8, new QTableWidgetItem("Description"));
        ui.tableWidgetItems->setColumnWidth(4, 120);
        ui.tableWidgetItems->setColumnWidth(5, 70);
        ui.tableWidgetItems->setColumnWidth(6, 140);
        ui.tableWidgetItems->setColumnWidth(7, 140);
    } else {
        ui.tableWidgetItems->setHorizontalHeaderItem(4, new QTableWidgetItem("Description"));
    }
}

void MainForm::initializeSpells() {
    ui.spellsLayout->setContentsMargins(4, 0, 0, 0);
    ui.spellTitle->setFont(ui.categoryTitle->font());
    ui.spellActionLayout->setStretch(1, 1);
    ui.spellSplitter->setHandleWidth(10);
    ui.spellSplitter->setStretchFactor(0, 1);
    ui.spellSplitter->setSizes({780, 285});
    ui.spellSplitter->setCollapsible(0, false);
    ui.spellPreview->document()->setDocumentMargin(16);

    auto *table = ui.tableWidgetSpells;
    table->setFont(font());
    table->setShowGrid(false);
    table->verticalHeader()->setDefaultSectionSize(43);
    table->setHorizontalHeaderLabels({"ID", "Name", "Level", "MP", "Effect"});
    auto *header = table->horizontalHeader();
    header->setStretchLastSection(false);
    header->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(1, QHeaderView::Stretch);
    header->setMinimumSectionSize(74);
    table->sortItems(0, Qt::AscendingOrder);
}

void MainForm::connectUIActions() {
    connect(ui.action_Quit, &QAction::triggered, this, &MainForm::close);
    connect(ui.action_LightTheme, &QAction::triggered, this, &MainForm::action_LightTheme_Click);
    connect(ui.action_DarkTheme, &QAction::triggered, this, &MainForm::action_DarkTheme_Click);
    connect(ui.action_About, &QAction::triggered, this, &MainForm::action_About_Click);
    connect(ui.action_Save, &QAction::triggered, this, &MainForm::action_SaveItemStore_Click);
    // Items section
    connect(ui.sections, &QListWidget::currentRowChanged, ui.tabWidgetSections, &QTabWidget::setCurrentIndex);
    connect(ui.tabWidgetSections, &QTabWidget::currentChanged, ui.sections, qOverload<int>(&QListWidget::setCurrentRow));
    connect(ui.saveButton, &QPushButton::clicked, ui.action_Save, &QAction::trigger);
    connect(ui.searchItems, &QLineEdit::textChanged, this, &MainForm::filterItems);
    connect(ui.tableWidgetItems, &QTableWidget::itemSelectionChanged, this, &MainForm::refreshPreview);
    auto *find = new QShortcut(QKeySequence::Find, ui.tabItems);
    find->setContext(Qt::WidgetWithChildrenShortcut);
    connect(find, &QShortcut::activated, this, [this] {
        ui.searchItems->setFocus();
        ui.searchItems->selectAll();
    });
    connect(ui.tabWidgetSections, &QTabWidget::currentChanged, this, [this](int) {
        updateSectionActions();
    });
    connect(ui.action_ManageItemsTextures, &QAction::triggered, this, &MainForm::action_ManageItemsTextures_Click);
    connect(ui.action_AddItem, &QAction::triggered, this, &MainForm::onPushButtonAddItemClick);
    connect(ui.action_EditItem, &QAction::triggered, this, &MainForm::onPushButtonEditItemClick);
    connect(ui.action_DeleteItem, &QAction::triggered, this, &MainForm::onPushButtonDeleteItemClick);
    connect(ui.pushButtonAddItem, &QPushButton::clicked, this, &MainForm::onPushButtonAddItemClick);
    connect(ui.pushButtonEditItem, &QPushButton::clicked, this, &MainForm::onPushButtonEditItemClick);
    connect(ui.pushButtonDeleteItem, &QPushButton::clicked, this, &MainForm::onPushButtonDeleteItemClick);
    connect(ui.tableWidgetItemCategories->selectionModel(), &QItemSelectionModel::selectionChanged, this, &MainForm::onTableWidgetItemCategoriesSelectionChanged);
    connect(ui.tableWidgetItems, &QTableWidget::itemDoubleClicked, this, &MainForm::onTableWidgetItemsDoubleClicked);
    tableWidgetItemsKeyWatcher.installOn(ui.tableWidgetItems);
    connect(&tableWidgetItemsKeyWatcher, &QTableWidgetKeyPressWatcher::keyPressed, this, &MainForm::onTableWidgetItemsKeyPressEvent);

    //Spells section
    connect(ui.action_ManageSpellsTextures, &QAction::triggered, this, &MainForm::action_ManageSpellsTextures_Click);
    connect(ui.action_AddSpell, &QAction::triggered, ui.pushButtonAddSpell, &QPushButton::click);
    connect(ui.action_EditSpell, &QAction::triggered, ui.pushButtonEditSpell, &QPushButton::click);
    connect(ui.action_DeleteSpell, &QAction::triggered, ui.pushButtonDeleteSpell, &QPushButton::click);
    connect(ui.pushButtonAddSpell, &QPushButton::clicked, this, &MainForm::onPushButtonAddSpellClick);
    connect(ui.pushButtonEditSpell, &QPushButton::clicked, this, &MainForm::onPushButtonEditSpellClick);
    connect(ui.pushButtonDeleteSpell, &QPushButton::clicked, this, &MainForm::onPushButtonDeleteSpellClick);
    connect(ui.tableWidgetSpells, &QTableWidget::itemDoubleClicked, ui.pushButtonEditSpell, &QPushButton::click);
    connect(ui.tableWidgetSpells, &QTableWidget::itemSelectionChanged, this, &MainForm::previewSpell);
    connect(ui.searchSpells, &QLineEdit::textChanged, this, &MainForm::filterSpells);
    auto *remove = new QShortcut(QKeySequence::Delete, ui.tableWidgetSpells);
    remove->setContext(Qt::WidgetShortcut);
    connect(remove, &QShortcut::activated, ui.pushButtonDeleteSpell, &QPushButton::click);
    auto *findTabSpell = new QShortcut(QKeySequence::Find, ui.tabSpells);
    findTabSpell->setContext(Qt::WidgetWithChildrenShortcut);
    connect(findTabSpell, &QShortcut::activated, this, [this] {
        ui.searchSpells->setFocus();
        ui.searchSpells->selectAll();
    });

    updateSectionActions();
}

void MainForm::updateSectionActions() {
    const bool itemsSelected = ui.tabWidgetSections->currentWidget() == ui.tabItems;
    const bool spellsSelected = ui.tabWidgetSections->currentWidget() == ui.tabSpells;
    const bool questsSelected = ui.tabWidgetSections->currentWidget() == ui.tabQuests;
    const bool storyFlagsSelected = ui.tabWidgetSections->currentWidget() == ui.tabStoryFlags;
    ui.tableWidgetItemCategories->setVisible(itemsSelected);
    ui.categoriesHeading->setVisible(itemsSelected);
    ui.navigationLayout->setAlignment(itemsSelected ? Qt::Alignment{} : Qt::AlignTop);
    if (itemsSelected) {
        filterItems();
    } else if (spellsSelected) {
        filterSpells();
    } else {
        ui.statusbar->clearMessage();
    }
    ui.menu_Items->menuAction()->setVisible(itemsSelected);
    ui.menu_Spells->menuAction()->setVisible(spellsSelected);
    ui.menu_Quests->menuAction()->setVisible(questsSelected);
    ui.menu_StoryFlags->menuAction()->setVisible(storyFlagsSelected);

}

void MainForm::functionAfterShown() {
    setWindowIcon(QIcon(":/GameDataEditor Icon.png"));
}

bool MainForm::event(QEvent *event) {
    const bool ret_val = QMainWindow::event(event);
    if (!m_functionAfterShownCalled && event->type() == QEvent::Paint) {
        m_functionAfterShownCalled = true;
        functionAfterShown();
    }
    return ret_val;
}

void MainForm::action_About_Click() {
    AboutBoxForm aboutBoxForm(this);
    aboutBoxForm.exec();
}

void MainForm::action_LightTheme_Click() {
    const auto filepath = (std::filesystem::path(m_userConfigFolder) / "config.json").string();
    ConfigurationManager configManager(filepath);
    if (configManager.load()) {
        configManager.setStringValue(MainForm::THEME_PATH, "Light");
        setAppStylesheet(configManager.getStringValue(MainForm::THEME_PATH));
        if (!configManager.save()) {
            ErrorMessage::show("An error occurred while saving the configuration file.",
                    configManager.getLastError());
        }
    } else {
        ErrorMessage::show("An error occurred while loading the configuration file.",
                configManager.getLastError());
    }
}

void MainForm::action_DarkTheme_Click() {
    const auto filepath = (std::filesystem::path(m_userConfigFolder) / "config.json").string();
    ConfigurationManager configManager(filepath);
    if (configManager.load()) {
        configManager.setStringValue(MainForm::THEME_PATH, "Dark");
        setAppStylesheet(configManager.getStringValue(MainForm::THEME_PATH));
        if (!configManager.save()) {
            ErrorMessage::show("An error occurred while saving the configuration file.",
                    configManager.getLastError());
        }
    } else {
        ErrorMessage::show("An error occurred while loading the configuration file.",
                configManager.getLastError());
    }
}

void MainForm::action_SaveItemStore_Click() {
    saveGameData();
}

bool MainForm::saveGameData() {
    if (!m_controller.saveGameData()) {
        ErrorMessage::show("Unable to save the game data.", m_controller.getLastError());
        return false;
    }
    refreshWindowTitle();
    return true;
}

void MainForm::closeEvent(QCloseEvent *event) {
    refreshWindowTitle();
    if (isWindowModified()) {
        const auto answer = QMessageBox::warning(this, tr("Unsaved changes"),
            tr("The game data has unsaved changes. Do you want to save before exiting?"),
            QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
            QMessageBox::Cancel);
        if (answer == QMessageBox::Cancel ||
            (answer == QMessageBox::Save && !saveGameData())) {
            event->ignore();
            return;
        }
    }
    event->accept();
}

void MainForm::refreshCategoriesTable() {
    const QSignalBlocker blocker(ui.tableWidgetItemCategories->selectionModel());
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

        ui.tableWidgetItemCategories->setItem(index, 0, categoryRow);
        if (category == selectedCategory) {
            ui.tableWidgetItemCategories->selectRow(index);
        }
        index++;
    }
    if (index > 0 && ui.tableWidgetItemCategories->selectedItems().isEmpty()) {
        ui.tableWidgetItemCategories->selectRow(0);
    }
}

void MainForm::refreshItemsTable() {
    const auto previousId = getSelectedTableElementId(ui.tableWidgetItems);
    const QSignalBlocker blocker(ui.tableWidgetItems);
    ui.categoryTitle->setText("Items");
    const bool sortingEnabled = ui.tableWidgetItems->isSortingEnabled();
    ui.tableWidgetItems->setSortingEnabled(false);
    ui.tableWidgetItems->model()->removeRows(0, ui.tableWidgetItems->rowCount());
    auto currentItemCategorySelections = ui.tableWidgetItemCategories->selectionModel()->selectedRows();
    if (currentItemCategorySelections.length() == 1) {
        auto selectedItemCategory = currentItemCategorySelections[0].data().toString().toStdString();
        ui.categoryTitle->setText(QString::fromStdString(selectedItemCategory));
        auto itemType = m_controller.getItemTypeFromCategoryName(selectedItemCategory);
        initializeItemsTableControl(itemType);
        auto itemsToDisplay = m_controller.getItemsFromCategory(selectedItemCategory);
        std::vector<std::string> itemIds;
        std::transform(itemsToDisplay.begin(),
                itemsToDisplay.end(),
                std::back_inserter(itemIds),
                [](const ItemListDisplay &itemDisplay) -> std::string { return itemDisplay.id; });
        auto itemIdsWithIcon = m_controller.getIconsFromItemIds(itemIds, getResourcesPath());
        int index = 0;
        for (const auto &item : itemsToDisplay) {
            ui.tableWidgetItems->insertRow(index);
            auto *idItem = new QTableWidgetItem(item.id.c_str());
            if (itemIdsWithIcon.contains(item.id)) {
                idItem->setIcon(itemIdsWithIcon[item.id]);
            }
            ui.tableWidgetItems->setItem(index, 0, idItem);
            ui.tableWidgetItems->setItem(index, 1, new QTableWidgetItem(item.name.c_str()));
            ui.tableWidgetItems->setItem(index, 2, new QTableWidgetItem(QString::number(item.defaultBuyPrice)));
            ui.tableWidgetItems->setItem(index, 3, new QTableWidgetItem(QString::number(item.defaultSellPrice)));
            const int descriptionColumn = std::visit([this, index](const auto &fields) {
                using Fields = std::decay_t<decltype(fields)>;
                if constexpr (std::is_same_v<Fields, gamedataeditor::controllers::WeaponListFields>) {
                    ui.tableWidgetItems->setItem(index, 4, new QTableWidgetItem(fields.bodyPart.c_str()));
                    ui.tableWidgetItems->setItem(index, 5, new QTableWidgetItem(QString::number(fields.attackGain)));
                    return 6;
                } else if constexpr (std::is_same_v<Fields, gamedataeditor::controllers::ArmorListFields>) {
                    ui.tableWidgetItems->setItem(index, 4, new QTableWidgetItem(fields.bodyPart.c_str()));
                    ui.tableWidgetItems->setItem(index, 5, new QTableWidgetItem(QString::number(fields.defenseGain)));
                    return 6;
                } else if constexpr (std::is_same_v<Fields, gamedataeditor::controllers::StatsItemListFields>) {
                    ui.tableWidgetItems->setItem(index, 4, new QTableWidgetItem(fields.statChanging.c_str()));
                    ui.tableWidgetItems->setItem(index, 5, new QTableWidgetItem(QString::number(fields.gain)));
                    ui.tableWidgetItems->setItem(index, 6, new QTableWidgetItem(fields.limitOfOneApplied ? "Yes" : "No"));
                    ui.tableWidgetItems->setItem(index, 7, new QTableWidgetItem(QString::number(fields.durationInTurns)));
                    return 8;
                }
                return 4;
            }, item.specificFields);
            ui.tableWidgetItems->setItem(index, descriptionColumn, new QTableWidgetItem(item.description.c_str()));
            if (descriptionColumn > 5) {
                auto *gain = ui.tableWidgetItems->item(index, 5);
                gain->setData(Qt::DisplayRole, gain->text().toDouble());
                gain->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            }
            for (int column : {2, 3}) {
                auto *price = ui.tableWidgetItems->item(index, column);
                price->setData(Qt::DisplayRole, price->text().toUInt());
                price->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            }
            index++;
        }
    }
    ui.tableWidgetItems->setSortingEnabled(sortingEnabled);
    auto *table = ui.tableWidgetItems;
    for (int column = 4; column < table->columnCount(); ++column) {
        table->setColumnHidden(column, column != 5);
    }
    if (previousId) {
        for (int row = 0; row < table->rowCount(); ++row) {
            if (table->item(row, 0)->text().toStdString() == *previousId) {
                table->selectRow(row);
                break;
            }
        }
    }
    filterItems();
}

void MainForm::filterItems() {
    auto *table = ui.tableWidgetItems;
    const auto query = ui.searchItems->text().trimmed();
    int first = -1;
    int count = 0;
    for (int row = 0; row < table->rowCount(); ++row) {
        const bool matches = table->item(row, 0)->text().contains(query, Qt::CaseInsensitive)
                          || table->item(row, 1)->text().contains(query, Qt::CaseInsensitive);
        table->setRowHidden(row, !matches);
        if (matches) {
            if (first < 0) {
                first = row;
            }
            ++count;
        }
    }
    if (first < 0) {
        table->clearSelection();
    } else if (!getSelectedTableElementId(ui.tableWidgetItems) || table->isRowHidden(table->currentRow())) {
        table->selectRow(first);
    }
    ui.statusbar->showMessage(tr("gameData.gdt     |     %1 of %2 items").arg(count).arg(table->rowCount()));
    refreshPreview();
    if (table->currentItem() && first >= 0) {
        table->scrollToItem(table->currentItem());
    }
}

void MainForm::refreshPreview() {
    auto *table = ui.tableWidgetItems;
    const auto rows = table->selectionModel()->selectedRows();
    const bool selected = rows.size() == 1 && !table->isRowHidden(rows.first().row());
    ui.pushButtonEditItem->setEnabled(selected);
    ui.pushButtonDeleteItem->setEnabled(selected);
    ui.action_EditItem->setEnabled(selected);
    ui.action_DeleteItem->setEnabled(selected);
    auto *preview = ui.itemPreview;
    preview->clear();
    QString html = "<h3>Item preview</h3>";
    if (!selected) {
        preview->setHtml(html + (table->rowCount() ? tr("No matching items.") : tr("No items yet.")));
        return;
    }

    const int row = rows.first().row();
    const auto value = [table, row](int column) {
        return table->item(row, column)->text().toHtmlEscaped();
    };
    const auto icon = table->item(row, 0)->icon();
    const auto sprite = icon.pixmap(128, 128);
    if (!sprite.isNull()) {
        preview->document()->addResource(QTextDocument::ImageResource, QUrl("sprite"),
            sprite.scaled(144, 144, Qt::KeepAspectRatio, Qt::FastTransformation));
        html += "<p align='center'><img src='sprite'></p>";
    }
    html += "<h2>" + value(1) + "</h2><code>" + value(0) + "</code>";
    const int description = table->columnCount() - 1;
    html += "<p>" + value(description) + "</p><hr><table width='100%' cellpadding='5'>";
    for (int column = 2; column < description; ++column) {
        html += "<tr><td>" + table->horizontalHeaderItem(column)->text().toHtmlEscaped()
              + "</td><td align='right'><b>" + value(column) + "</b></td></tr>";
    }
    preview->setHtml(html + "</table>");
}

QIcon MainForm::getCategoryIcon(const std::string &categoryName) {
    if (categoryName == "Weapon") {
        return QIcon(":/sword.png");
    } 
    if (categoryName == "Armor") {
        return QIcon(":/shield.png");
    } 
    if (categoryName == "Stats Item") {
        return QIcon(":/statsitem.png");
    } 
    return QIcon(":/item.png");
}

const std::string &MainForm::getExecutablePath() {
    if (m_executablePath.empty()) {
        char result[PATH_MAX] = {};
        ssize_t count = readlink("/proc/self/exe", result, PATH_MAX);
        if (count != -1) {
            m_executablePath = dirname(result);
        }
    }
    return m_executablePath;
}

const std::string &MainForm::getResourcesPath() {
    if (m_resourcesPath.empty()) {
        m_resourcesPath = fmt::format("{0}/resources/", getExecutablePath());
    }
    return m_resourcesPath;
}

void MainForm::setAppStylesheet(const std::string &style) {
    const bool dark = style != "Light";
    ui.action_LightTheme->setChecked(!dark);
    ui.action_DarkTheme->setChecked(dark);
    QFile file(":/workspace.qss");
    setStyleSheet(dark && file.open(QFile::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString());
}

void MainForm::refreshWindowTitle() {
    setWindowTitle("The Warrior — Game Data Editor[*]");
    const bool dirty = m_controller.isDirty();
    setWindowModified(dirty);
    ui.saveButton->setVisible(dirty);
}

void MainForm::onTableWidgetItemCategoriesSelectionChanged() {
    const QSignalBlocker blocker(ui.searchItems);
    ui.searchItems->clear();
    refreshItemsTable();
}

void MainForm::onTableWidgetItemsDoubleClicked(QTableWidgetItem *item) {
    if (item != nullptr) {
        onPushButtonEditItemClick();
    }
}

void MainForm::onTableWidgetItemsKeyPressEvent(int key, int, int) {
    if (key == Qt::Key_Delete) {
        onPushButtonDeleteItemClick();
    }
}

void MainForm::action_ManageItemsTextures_Click() {
    ManageTexturesForm manageTexturesForm(this,
        getResourcesPath(),
        m_controller.getItemStoreForEdition());
    manageTexturesForm.exec();
    if (manageTexturesForm.isDirty()) {
        refreshItemsTable();
        refreshWindowTitle();
    }
}

void MainForm::onPushButtonAddItemClick() {
    AddItemChooserForm addItemChooserForm(this);
    if (addItemChooserForm.exec() == QDialog::Accepted) {
        std::unique_ptr<QDialog> dialog = getItemTypeForm(addItemChooserForm.getResult(),
                std::nullopt);
        if (dialog != nullptr && dialog->exec() == QDialog::Accepted) {
            refreshWindowTitle();
            refreshCategoriesTable();
            refreshItemsTable();
        }
    }
}

void MainForm::onPushButtonEditItemClick() {
    if (auto itemId = getSelectedTableElementId(ui.tableWidgetItems); itemId.has_value()) {
        auto itemType = m_controller.getItemTypeFromItemId(itemId.value());
        if (itemType.has_value()) {
            std::unique_ptr<QDialog> dialog = getItemTypeForm(itemType.value(), itemId.value());
            if (dialog != nullptr && dialog->exec() == QDialog::Accepted) {
                refreshWindowTitle();
                refreshCategoriesTable();
                refreshItemsTable();
            }
        } else {
            ErrorMessage::show("Unable to get the type of the selected item.");
        }
    }
}

void MainForm::onPushButtonDeleteItemClick() {
    if (auto itemId = getSelectedTableElementId(ui.tableWidgetItems); itemId.has_value()) {
        QMessageBox msgBox(this);
        msgBox.setText(fmt::format("Are you sure you want to delete the item {0}?", itemId.value()).c_str());
        msgBox.setWindowTitle("Confirmation");
        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Cancel);
        if (msgBox.exec() == QMessageBox::Yes) {
            if (!m_controller.deleteItem(itemId.value())) {
                const auto &referencesResult = m_controller.getItemMapReferencesAfterDeletionAttempt();
                if (referencesResult.empty()) {
                    ErrorMessage::show("Unable to remove the item.", m_controller.getLastError());
                } else {
                    ItemDeletionReferencesResultForm referenceForm(this, referencesResult);
                    referenceForm.exec();
                }
            }
            refreshWindowTitle();
            refreshCategoriesTable();
            refreshItemsTable();
        }
    }
}

void MainForm::refreshSpells(const QString &preferredId) {
    auto *table = ui.tableWidgetSpells;
    const QSignalBlocker blocker(table);
    table->setSortingEnabled(false);
    table->setRowCount(0);
    for (const auto &spell : m_controller.getSpellStore().getSpells()) {
        const int row = table->rowCount();
        table->insertRow(row);
        auto *id = new QTableWidgetItem(QString::fromStdString(spell->getId()));
        table->setItem(row, 0, id);
        table->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(spell->getName())));
        auto *level = new QTableWidgetItem();
        level->setData(Qt::DisplayRole, spell->getRequiredLevel());
        table->setItem(row, 2, level);
        auto *cost = new QTableWidgetItem();
        cost->setData(Qt::DisplayRole, spell->getMpCost());
        table->setItem(row, 3, cost);
        table->setItem(row, 4, new QTableWidgetItem(effectName(spell->getEffectType())));
        if (id->text() == preferredId) {
            table->selectRow(row);
        }
    }
    table->setSortingEnabled(true);
    filterSpells();
}

void MainForm::filterSpells() {
    auto *table = ui.tableWidgetSpells;
    const auto query = ui.searchSpells->text().trimmed();
    int first = -1;
    int count = 0;
    for (int row = 0; row < table->rowCount(); ++row) {
        const bool match = table->item(row, 0)->text().contains(query, Qt::CaseInsensitive)
                        || table->item(row, 1)->text().contains(query, Qt::CaseInsensitive);
        table->setRowHidden(row, !match);
        if (match) {
            if (first < 0) {
                first = row;
            }
            ++count;
        }
    }
    if (first < 0) {
        table->clearSelection();
    } else if (!selectedSpell()) {
        table->selectRow(first);
    }
    ui.statusbar->showMessage(tr("gameData.gdt     |     %1 of %2 spells").arg(count).arg(table->rowCount()));
    if (first >= 0 && table->currentItem() != nullptr) {
        table->scrollToItem(table->currentItem());
    }
    previewSpell();
}

std::shared_ptr<const Spell> MainForm::selectedSpell() {
    auto *table = ui.tableWidgetSpells;
    const auto rows = table->selectionModel()->selectedRows();
    if (rows.isEmpty() || table->isRowHidden(rows.first().row())) {
        return nullptr;
    }
    return m_controller.getSpellStore().findSpell(rows.first().data().toString().toStdString());
}

static QPixmap spellSprite(const Spell &spell, const thewarrior::models::TextureContainer &textures,
                           const std::string &resourcesPath) {
    const gamedataeditor::controllers::TexturePickerController picker(textures);
    const auto &name = spell.getTextureName();
    const auto texture = picker.getTextureByName(name);
    const int index = spell.getTextureIndex();
    if (!texture || index < 0) {
        return {};
    }
    const auto &info = texture->get();
    const QSize tile(info.getTileWidth(), info.getTileHeight());
    const QPixmap sheet(QString::fromStdString(picker.getTextureFileName(resourcesPath, name)));
    if (sheet.isNull() || tile.isEmpty() || sheet.size() != QSize(info.getWidth(), info.getHeight()) ||
        sheet.width() % tile.width() || sheet.height() % tile.height() ||
        index / (sheet.width() / tile.width()) >= sheet.height() / tile.height()) {
        return {};
    }
    return picker.getTextureTileImageFromTexture(&sheet, index, name);
}

void MainForm::previewSpell() {
    const auto spell = selectedSpell();
    ui.pushButtonEditSpell->setEnabled(spell != nullptr);
    ui.pushButtonDeleteSpell->setEnabled(spell != nullptr);
    ui.action_EditSpell->setEnabled(spell != nullptr);
    ui.action_DeleteSpell->setEnabled(spell != nullptr);
    ui.spellPreview->clear();
    QString html = "<h3>Spell preview</h3>";
    if (spell == nullptr) {
        ui.spellPreview->setHtml(html + (ui.tableWidgetSpells->rowCount() != 0
            ? tr("No matching spells.") : tr("No spells yet. Use Add Spell to create one.")));
        return;
    }
    const auto sprite = spellSprite(*spell, m_controller.getSpellStore().getTextureContainer(), getResourcesPath());
    if (!sprite.isNull()) {
        ui.spellPreview->document()->addResource(QTextDocument::ImageResource, QUrl("sprite"),
            sprite.scaled(144, 144, Qt::KeepAspectRatio, Qt::FastTransformation));
        html += "<p align='center'><img src='sprite'></p>";
    }
    html += "<h2>" + QString::fromStdString(spell->getName()).toHtmlEscaped() + "</h2><code>"
          + QString::fromStdString(spell->getId()).toHtmlEscaped() + "</code><p>"
          + QString::fromStdString(spell->getDescription()).toHtmlEscaped().replace("\n", "<br>") + "</p><hr>";
    html += tr("<p>Level %1 &nbsp; · &nbsp; %2 MP</p><b>%3</b><p>Magnitude %4</p>")
        .arg(spell->getRequiredLevel()).arg(spell->getMpCost()).arg(effectName(spell->getEffectType()))
        .arg(spell->getMagnitude());
    if (spell->getEffectType() == SpellEffectType::TemporaryDefense) {
        html += tr("<p>Duration in enemy turns: %1</p>").arg(spell->getDurationInTurn());
    }
    html += spell->getUsageContext() == SpellUsageContext::BattleOnly ? tr("Battle only") : tr("Battle and exploration");
    ui.spellPreview->setHtml(html);
}    

void MainForm::action_ManageSpellsTextures_Click() {
    ManageTexturesForm manageTexturesForm(this,
        getResourcesPath(),
        m_controller.getSpellStoreForEdition());
    manageTexturesForm.exec();
    if (manageTexturesForm.isDirty()) {
        refreshSpells();
        refreshWindowTitle();
    }
}

void MainForm::onPushButtonAddSpellClick() {
    EditSpellForm addSpellForm(this,
        getResourcesPath(),
        m_controller.getSpellStoreForEdition(),
        std::nullopt);
    if (addSpellForm.exec() == QDialog::Accepted) {
        refreshWindowTitle();
        refreshSpells();
    }
}

void MainForm::onPushButtonEditSpellClick() {
    if (auto spellId = getSelectedTableElementId(ui.tableWidgetSpells); spellId.has_value()) {
        EditSpellForm editSpellForm(this,
            getResourcesPath(),
            m_controller.getSpellStoreForEdition(),
            spellId
        );
        if (editSpellForm.exec() == QDialog::Accepted) {
            refreshWindowTitle();
            refreshSpells();
        }
    }
}

void MainForm::onPushButtonDeleteSpellClick() {
    if (auto spellId = getSelectedTableElementId(ui.tableWidgetSpells); spellId.has_value()) {
        QMessageBox msgBox(this);
        msgBox.setText(fmt::format("Are you sure you want to delete the spell {0}?", spellId.value()).c_str());
        msgBox.setWindowTitle("Confirmation");
        msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel);
        msgBox.setDefaultButton(QMessageBox::Cancel);
        if (msgBox.exec() == QMessageBox::Yes) {
            if (!m_controller.deleteSpell(spellId.value())) {
                ErrorMessage::show(m_controller.getLastError());
            }
            refreshWindowTitle();
            refreshSpells();
        }
    }
}

std::optional<std::string> MainForm::getSelectedTableElementId(QTableWidget *table) const {
    if (table == nullptr) {
        return std::nullopt;
    }
    auto selectedRows = table->selectionModel()->selectedRows();
    if (selectedRows.count() == 1) {
        return selectedRows[0].data().toString().toStdString();
    }
    return std::nullopt;
}

std::unique_ptr<QDialog> MainForm::getItemTypeForm(ItemType itemType, const std::optional<std::string> &itemIdToEdit) {
    std::unique_ptr<QDialog> dialog = nullptr;
    switch (itemType) {
        case ItemType::Item:
            dialog = std::make_unique<EditItemForm>(this,
                    getResourcesPath(),
                    m_controller.getItemStoreForEdition(),
                    itemIdToEdit);
            break;
        case ItemType::Weapon:
            dialog = std::make_unique<EditWeaponItemForm>(this,
                    getResourcesPath(),
                    m_controller.getItemStoreForEdition(),
                    itemIdToEdit);
            break;
        case ItemType::Armor:
            dialog = std::make_unique<EditArmorItemForm>(this,
                    getResourcesPath(),
                    m_controller.getItemStoreForEdition(),
                    itemIdToEdit);
            break;
        case ItemType::StatsItem:
            dialog = std::make_unique<EditStatsItemForm>(this,
                    getResourcesPath(),
                    m_controller.getItemStoreForEdition(),
                    itemIdToEdit);
            break;
    }
    return dialog;
}
