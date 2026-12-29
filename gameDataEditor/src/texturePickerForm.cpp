#include "texturePickerForm.hpp"
#include <QMouseEvent>
#include <QSignalBlocker>
#include <QTimer>

using namespace gamedataeditor::controllers;
using namespace thewarrior::models;

TexturePickerForm::TexturePickerForm(QWidget *parent,
        const std::string &resourcesPath,
        const TextureContainer &textureContainer)
    : QDialog(parent),
    ui(Ui::texturePickerFormClass()),
    m_resourcesPath(resourcesPath),
    m_controller(textureContainer)
{
    ui.setupUi(this);
    setWindowIcon(QIcon(":/GameDataEditor Icon.png"));
    ui.tilePanel->setFixedWidth(184);
    ui.labelSelectedTexture->setFixedSize(152, 152);
    ui.labelImageTexture->setCursor(Qt::PointingHandCursor);
    m_outline = new QFrame(ui.labelImageTexture);
    m_outline->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_outline->setStyleSheet("border: 2px solid #619aff; background: rgba(70, 125, 255, 32);");
    connectUIActions();
    refreshTextureComboBox();
}

void TexturePickerForm::refreshTextureComboBox()
{
    const QSignalBlocker blocker(ui.comboBoxTexture);
    ui.comboBoxTexture->clear();
    for (const auto &texture : m_controller.getTextureNames()) {
        ui.comboBoxTexture->addItem(QString::fromStdString(texture));
    }
    onComboBoxTextureCurrentIndexChanged();
}

void TexturePickerForm::connectUIActions()
{
    connect(ui.zoom, qOverload<int>(&QComboBox::currentIndexChanged), this, &TexturePickerForm::refreshSheet);
    connect(ui.spinBoxTextureIndex, qOverload<int>(&QSpinBox::valueChanged),
            this, &TexturePickerForm::displaySelectedTile);
    connect(ui.pushButtonCancel, &QPushButton::clicked, this, &TexturePickerForm::onPushButtonCancelClick);
    connect(ui.pushButtonOK, &QPushButton::clicked, this, &TexturePickerForm::onPushButtonOKClick);
    connect(ui.labelImageTexture, &QClickableLabel::onMouseReleaseEvent, this, &TexturePickerForm::onLabelImageTextureMouseReleaseEvent);
    connect(ui.comboBoxTexture, static_cast<void(QComboBox::*)(int)>(&QComboBox::currentIndexChanged), this, &TexturePickerForm::onComboBoxTextureCurrentIndexChanged);
}


void TexturePickerForm::setCurrentSelection(const std::string &textureName,
        int textureIndex)
{
    const int row = ui.comboBoxTexture->findText(QString::fromStdString(textureName));
    ui.comboBoxTexture->setCurrentIndex(row);
    if (row >= 0 && !m_sheet.isNull()) {
        ui.spinBoxTextureIndex->setValue(textureIndex);
    }
}

PickerResult TexturePickerForm::getResult() const
{
    return {ui.comboBoxTexture->currentText().toStdString(), ui.spinBoxTextureIndex->value()};
}

void TexturePickerForm::onPushButtonCancelClick()
{
    reject();
}

void TexturePickerForm::onPushButtonOKClick()
{
    if (!m_sheet.isNull()) {
        accept();
    }
}

void TexturePickerForm::onLabelImageTextureMouseReleaseEvent(QMouseEvent *event)
{
    if (m_sheet.isNull() || event->button() != Qt::LeftButton ||
        !ui.labelImageTexture->rect().contains(event->pos())) {
        return;
    }
    const int scale = ui.zoom->currentIndex() + 1;
    // The controller measures Y from the bottom edge of the sheet.
    const Point<> position(event->pos().x() / scale, event->pos().y() / scale + 1);
    ui.spinBoxTextureIndex->setValue(m_controller.getTextureIndexFromPosition(
        position, ui.comboBoxTexture->currentText().toStdString()));
}

void TexturePickerForm::displaySelectedTile()
{
    if (m_sheet.isNull()) {
        return;
    }
    const auto selection = getResult();
    const auto sprite = m_controller.getTextureTileImageFromTexture(
        &m_sheet, selection.textureIndex, selection.textureName);
    ui.labelSelectedTexture->setPixmap(sprite.scaled(128, 128, Qt::KeepAspectRatio, Qt::FastTransformation));

    const int columns = m_sheet.width() / m_tileSize.width();
    const int row = m_sheet.height() / m_tileSize.height() - 1 - selection.textureIndex / columns;
    const QSize size = m_tileSize * (ui.zoom->currentIndex() + 1);
    m_outline->setGeometry((selection.textureIndex % columns) * size.width(), row * size.height(),
                           size.width(), size.height());
    m_outline->show();
    QTimer::singleShot(0, this, [this] {
        if (!m_sheet.isNull()) {
            ui.scrollArea->ensureWidgetVisible(m_outline);
        }
    });
}

void TexturePickerForm::refreshSheet()
{
    if (m_sheet.isNull()) {
        return;
    }
    const auto size = m_sheet.size() * (ui.zoom->currentIndex() + 1);
    ui.labelImageTexture->setFixedSize(size);
    ui.gridLayout_3->activate();
    ui.scrollAreaWidgetContents_2->setMinimumSize(ui.gridLayout_3->minimumSize());
    ui.labelImageTexture->setPixmap(m_sheet.scaled(size, Qt::KeepAspectRatio, Qt::FastTransformation));
    displaySelectedTile();
}

void TexturePickerForm::onComboBoxTextureCurrentIndexChanged()
{
    const auto name = ui.comboBoxTexture->currentText().toStdString();
    const auto texture = m_controller.getTextureByName(name);
    m_sheet = QPixmap();
    if (texture) {
        const auto &info = texture->get();
        m_tileSize = QSize(info.getTileWidth(), info.getTileHeight());
        m_sheet.load(QString::fromStdString(m_controller.getTextureFileName(m_resourcesPath, name)));
        if (m_tileSize.isEmpty() || m_sheet.size() != QSize(info.getWidth(), info.getHeight()) ||
            m_sheet.width() % m_tileSize.width() || m_sheet.height() % m_tileSize.height()) {
            m_sheet = QPixmap();
        }
    }
    const QSignalBlocker blocker(ui.spinBoxTextureIndex);
    ui.spinBoxTextureIndex->setValue(0);
    ui.spinBoxTextureIndex->setEnabled(!m_sheet.isNull());
    ui.pushButtonOK->setEnabled(!m_sheet.isNull());
    ui.zoom->setEnabled(!m_sheet.isNull());
    if (m_sheet.isNull()) {
        m_outline->hide();
        ui.labelSelectedTexture->clear();
        ui.dimensions->clear();
        ui.labelImageTexture->setText(texture ? tr("Check the texture file and tile dimensions.")
                                              : tr("No texture selected."));
        ui.labelImageTexture->setFixedSize(ui.labelImageTexture->sizeHint());
        ui.scrollAreaWidgetContents_2->setMinimumSize(0, 0);
        return;
    }
    const int count = (m_sheet.width() / m_tileSize.width()) * (m_sheet.height() / m_tileSize.height());
    ui.spinBoxTextureIndex->setMaximum(count - 1);
    ui.dimensions->setText(tr("%1 × %2 px per tile").arg(m_tileSize.width()).arg(m_tileSize.height()));
    refreshSheet();
}
