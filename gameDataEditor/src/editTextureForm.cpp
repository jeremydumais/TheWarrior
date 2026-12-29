#include "editTextureForm.hpp"
#include <QFileDialog>
#include <QDir>
#include <QTimer>
#include "texturePreview.hpp"
#include <QMessageBox>
#include <fmt/format.h>
#include <qslider.h>
#include <memory>
#include <utility>
#include "editTextureFormController.hpp"
#include "errorMessage.hpp"

using commoneditor::ui::ErrorMessage;
using commoneditor::ui::EditTextureFormController;
using commoneditor::ui::TextureDTO;

EditTextureForm::EditTextureForm(QWidget *parent,
        const std::string &resourcesPath,
        std::unique_ptr<TextureDTO> originalTexture,
        const std::vector<std::string> &allTextureNames,
        bool isTextureAlreadyUsed)
    : QDialog(parent),
    ui(Ui::editTextureFormClass()),
    m_isEditMode(originalTexture != nullptr),
    m_isTextureAlreadyUsed(isTextureAlreadyUsed),
    m_controller(EditTextureFormController(std::move(originalTexture),
                allTextureNames,
                resourcesPath)) {
    ui.setupUi(this);
    setWindowIcon(QIcon(":/GameDataEditor Icon.png"));
    connect(ui.pushButtonOK, &QPushButton::clicked, this, &EditTextureForm::onPushButtonOK);
    connect(ui.pushButtonCancel, &QPushButton::clicked, this, &EditTextureForm::reject);
    connect(ui.lineEditName, &QLineEdit::textChanged, this, &EditTextureForm::onLineEditNameTextChanged);
    connect(ui.pushButtonOpenFilename, &QPushButton::clicked, this, &EditTextureForm::onPushButtonOpenFilenameClick);
    connect(ui.spinBoxTileWidth, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged), this, &EditTextureForm::onSpinBoxTileWidthValueChanged);
    connect(ui.spinBoxTileHeight, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged), this, &EditTextureForm::onSpinBoxTileHeightValueChanged);
    connect(ui.horizontalSliderZoom, &QSlider::valueChanged, this, &EditTextureForm::onHorizontalSliderZoomChanged);
    connect(ui.pushButtonGridBlack, &QPushButton::clicked, this, &EditTextureForm::onPushButtonGridBlackClick);
    connect(ui.pushButtonGridWhite, &QPushButton::clicked, this, &EditTextureForm::onPushButtonGridWhiteClick);

    if (!m_isEditMode) {
        this->setWindowTitle("Add texture");
    } else {
        this->setWindowTitle("Edit texture");
        ui.pushButtonOK->setText(tr("&Apply changes"));
        loadExistingItemToForm();
    }
    ui.dialogTitle->setText(windowTitle());
    if (m_isTextureAlreadyUsed) {
        ui.lineEditName->setToolTip(tr("Items use this texture, so its name is locked."));
        ui.lineEditName->setEnabled(false);
    }
    refreshZoomDisplayValue();
}

std::unique_ptr<TextureDTO> EditTextureForm::getTextureInfo() const {
    return m_controller.createTextureDTOFromFields();
}

void EditTextureForm::loadExistingItemToForm() {
    const auto &texture = m_controller.getOriginalTexture();
    ui.lineEditName->setText(texture.name.c_str());
    ui.lineEditFilename->setText(texture.filename.c_str());
    ui.labelImageWidth->setText(tr("%1 px").arg(texture.width));
    ui.labelImageHeight->setText(tr("%1 px").arg(texture.height));
    ui.spinBoxTileWidth->setValue(texture.tileWidth);
    ui.spinBoxTileHeight->setValue(texture.tileHeight);
    m_controller.loadTextureImage(texture.filename);
    refreshTextureImage();
    revealFirstTile();
}

void EditTextureForm::revealFirstTile() {
    const QDir textures(QString::fromStdString(m_controller.getResourcesPath()) + "/textures");
    const QImage image(textures.filePath(ui.lineEditFilename->text()));
    if (image.isNull()) {
        return;
    }
    const auto tile = gamedataeditor::firstVisibleTile(image, ui.spinBoxTileWidth->value(),
                                                       ui.spinBoxTileHeight->value());
    // Wait until the scroll area has laid out the full image.
    QTimer::singleShot(0, this, [this, tile] {
        const auto center = tile.center() * (ui.horizontalSliderZoom->value() / 100.0);
        const auto point = ui.labelImage->mapTo(ui.scrollAreaWidgetContents, center);
        ui.scrollArea->ensureVisible(point.x(), point.y(), 60, 80);
    });
}

void EditTextureForm::refreshTextureImage() {
    const auto pixmap = m_controller.getTextureToDisplay();
    if (pixmap && !ui.lineEditFilename->text().isEmpty()) {
        ui.labelImage->setPixmap(*pixmap);
        ui.labelImage->setFixedSize(pixmap->size());
    } else {
        ui.labelImage->setText(ui.lineEditFilename->text().isEmpty()
            ? tr("Choose an image to preview the tile grid.") : tr("Image unavailable"));
        ui.labelImage->setFixedSize(ui.labelImage->sizeHint());
    }
}

void EditTextureForm::refreshZoomDisplayValue() {
    ui.labelZoomValue->setText(fmt::format("{}%", ui.horizontalSliderZoom->value()).c_str());
}

void EditTextureForm::onPushButtonOK() {
    auto textureInfo = m_controller.createTextureDTOFromFields();

    if (!m_controller.validateTextureOperation(std::move(textureInfo))) {
        ErrorMessage::show(m_controller.getLastError());
        return;
    }
    accept();
}

void EditTextureForm::onLineEditNameTextChanged(const QString &text) {
    m_controller.setName(text.toStdString());
}

void EditTextureForm::onPushButtonOpenFilenameClick() {
    QString fullFilePath { QFileDialog::getOpenFileName(this,
            tr("Open Texture"),
            QString::fromStdString(m_controller.getResourcesPath()) + "/textures",
            tr("Images (*.png)")) };
    if (fullFilePath.isEmpty()) {
        return;
    }
    QFileInfo fileInfo(fullFilePath);
    const QDir textures(QString::fromStdString(m_controller.getResourcesPath()) + "/textures");
    if (fileInfo.dir().canonicalPath() != textures.canonicalPath()) {
        ErrorMessage::show("Choose a PNG in the textures folder.");
        return;
    }
    std::string filename { fileInfo.fileName().toStdString() };
    ui.lineEditFilename->setText(filename.c_str());
    if (auto result = m_controller.loadTextureImage(filename); result.Success) {
        ui.labelImageWidth->setText(tr("%1 px").arg(result.TextureWidth));
        ui.labelImageHeight->setText(tr("%1 px").arg(result.TextureHeight));
        refreshTextureImage();
        revealFirstTile();
    } else {
        ErrorMessage::show(m_controller.getLastError());
        ui.lineEditFilename->clear();
        ui.labelImageWidth->setText("—");
        ui.labelImageHeight->setText("—");
        refreshTextureImage();
    }
}

void EditTextureForm::onSpinBoxTileWidthValueChanged(int value) {
    m_controller.setTileWidth(value);
    refreshTextureImage();
}

void EditTextureForm::onSpinBoxTileHeightValueChanged(int value) {
    m_controller.setTileHeight(value);
    refreshTextureImage();
}

void EditTextureForm::onHorizontalSliderZoomChanged(int value) {
    m_controller.setZoom(value);
    refreshZoomDisplayValue();
    refreshTextureImage();
}

void EditTextureForm::onPushButtonGridBlackClick() {
    m_controller.setGridColor(QColor::fromRgb(0, 0, 0));
    refreshTextureImage();
}

void EditTextureForm::onPushButtonGridWhiteClick() {
    m_controller.setGridColor(QColor::fromRgb(255, 255, 255));
    refreshTextureImage();
}
