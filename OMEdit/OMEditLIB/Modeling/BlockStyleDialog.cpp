/*
 * This file is part of OpenModelica.
 *
 * Copyright (c) 1998-2026, Open Source Modelica Consortium (OSMC),
 * c/o Linköpings universitet, Department of Computer and Information Science,
 * SE-58183 Linköping, Sweden.
 *
 * All rights reserved.
 *
 * THIS PROGRAM IS PROVIDED UNDER THE TERMS OF AGPL VERSION 3 LICENSE OR
 * THIS OSMC PUBLIC LICENSE (OSMC-PL) VERSION 1.8.
 * ANY USE, REPRODUCTION OR DISTRIBUTION OF THIS PROGRAM CONSTITUTES
 * RECIPIENT'S ACCEPTANCE OF THE OSMC PUBLIC LICENSE OR THE GNU AGPL
 * VERSION 3, ACCORDING TO RECIPIENTS CHOICE.
 *
 * The OpenModelica software and the OSMC (Open Source Modelica Consortium)
 * Public License (OSMC-PL) are obtained from OSMC, either from the above
 * address, from the URLs:
 * http://www.openmodelica.org or
 * https://github.com/OpenModelica/ or
 * http://www.ida.liu.se/projects/OpenModelica,
 * and in the OpenModelica distribution.
 *
 * GNU AGPL version 3 is obtained from:
 * https://www.gnu.org/licenses/licenses.html#GPL
 *
 * This program is distributed WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE, EXCEPT AS EXPRESSLY SET FORTH
 * IN THE BY RECIPIENT SELECTED SUBSIDIARY LICENSE CONDITIONS OF OSMC-PL.
 *
 * See the full OSMC Public License conditions for more details.
 *
 */

#include "BlockStyleDialog.h"
#include "Element/Element.h"
#include "Util/Helper.h"
#include "Util/StringHandler.h"
#include "Util/Style.h"

#include <QCheckBox>
#include "Modeling/CanvasTools.h"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QRadioButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QToolButton>
#include <QVBoxLayout>

/*!
 * \brief samplePixmap
 * Returns a picture of a small circuit in the style.
 * \param settings
 * \param size
 * \param devicePixelRatio
 * \return
 */
static QPixmap samplePixmap(const BlockStyle::Settings &settings, const QSize &size, qreal devicePixelRatio)
{
  QPixmap pixmap(size * devicePixelRatio);
  pixmap.setDevicePixelRatio(devicePixelRatio);
  pixmap.fill(Qt::transparent);
  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing);
  QPainterPath path;
  path.addRoundedRect(QRectF(QPointF(0.5, 0.5), QSizeF(size) - QSizeF(1, 1)), 6, 6);
  painter.setClipPath(path);
  BlockStyle::drawSample(&painter, QRectF(QPointF(0, 0), size), settings);
  painter.setClipping(false);
  painter.setPen(Style::borderStrongColor());
  painter.setBrush(Qt::NoBrush);
  painter.drawPath(path);
  return pixmap;
}

/*!
 * \brief createSlider
 * \param minimum
 * \param maximum
 * \return
 */
static QSlider* createSlider(int minimum, int maximum)
{
  QSlider *pSlider = new QSlider(Qt::Horizontal);
  pSlider->setRange(minimum, maximum);
  pSlider->setMinimumWidth(180);
  return pSlider;
}

BlockStyleDialog::BlockStyleDialog(QWidget *pParent)
  : QDialog(pParent), mOriginalSettings(BlockStyle::instance()->settings())
{
  setWindowTitle(QString("%1 - %2").arg(Helper::applicationName, tr("Block Style")));
  QLabel *pTitleLabel = new QLabel(tr("Block style"));
  pTitleLabel->setProperty("role", "title");
  QLabel *pCaptionLabel = new QLabel(tr("Changes how blocks and wires are drawn. Your models stay the same."));
  pCaptionLabel->setProperty("role", "caption");
  // presets
  const QSize sampleSize(184, 92);
  mpPresetsListWidget = new QListWidget;
  mpPresetsListWidget->setIconSize(sampleSize);
  mpPresetsListWidget->setSpacing(2);
  mpPresetsListWidget->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  mpPresetsListWidget->setMinimumWidth(420);
  mpPresetsListWidget->setMinimumHeight(5 * (sampleSize.height() + 14));
  mpPresetsListWidget->setWordWrap(true);
  foreach (const QString &preset, BlockStyle::presets()) {
    // the same picture for a selected item, Qt tints it otherwise
    const QPixmap sample = samplePixmap(BlockStyle::presetSettings(preset), sampleSize, devicePixelRatioF());
    QIcon icon(sample);
    icon.addPixmap(sample, QIcon::Selected);
    QListWidgetItem *pItem = new QListWidgetItem(icon, QString("%1\n%2").arg(BlockStyle::presetName(preset), BlockStyle::presetDescription(preset)),
                                                 mpPresetsListWidget);
    pItem->setData(Qt::UserRole, preset);
  }
  // settings
  mpPreviewLabel = new QLabel;
  mpPreviewLabel->setAlignment(Qt::AlignCenter);
  mpPaletteComboBox = new QComboBox;
  mpPaletteComboBox->addItem(tr("As in the library"), BlockStyle::OriginalPalette);
  mpPaletteComboBox->addItem(tr("Soft, one colour for each kind of physics"), BlockStyle::SoftPalette);
  mpPaletteComboBox->addItem(tr("One colour"), BlockStyle::MonoPalette);
  mpSheetComboBox = new QComboBox;
  mpSheetComboBox->addItem(tr("Same as the window"), BlockStyle::AutomaticSheet);
  mpSheetComboBox->addItem(tr("Light"), BlockStyle::LightSheet);
  mpSheetComboBox->addItem(tr("Dark"), BlockStyle::DarkSheet);
  mpSheetComboBox->addItem(tr("Blueprint"), BlockStyle::BlueprintSheet);
  mpLineWidthSlider = createSlider(5, 40);
  mpCornerRadiusSlider = createSlider(0, 40);
  mpPortSizeSlider = createSlider(40, 140);
  mpPortShapeComboBox = new QComboBox;
  mpPortShapeComboBox->addItem(tr("As in the library"), BlockStyle::OriginalPort);
  mpPortShapeComboBox->addItem(tr("Squares"), BlockStyle::SquarePort);
  mpPortShapeComboBox->addItem(tr("Circles"), BlockStyle::CirclePort);
  mpFlatFillsCheckBox = new QCheckBox(tr("Flat colours instead of shading"));
  mpCardCheckBox = new QCheckBox(tr("Put each block on a card"));
  mpShadowCheckBox = new QCheckBox(tr("Shadow below the cards"));
  mpHorizontalLabelsCheckBox = new QCheckBox(tr("Keep names horizontal on rotated blocks"));
  mpRoundedWiresCheckBox = new QCheckBox(tr("Rounded wire corners"));
  QFormLayout *pFormLayout = new QFormLayout;
  pFormLayout->setVerticalSpacing(10);
  pFormLayout->setHorizontalSpacing(16);
  pFormLayout->addRow(tr("Colours"), mpPaletteComboBox);
  pFormLayout->addRow(tr("Sheet"), mpSheetComboBox);
  pFormLayout->addRow(tr("Line thickness"), mpLineWidthSlider);
  pFormLayout->addRow(tr("Round corners"), mpCornerRadiusSlider);
  pFormLayout->addRow(tr("Ports"), mpPortShapeComboBox);
  pFormLayout->addRow(tr("Port size"), mpPortSizeSlider);
  pFormLayout->addRow(mpFlatFillsCheckBox);
  pFormLayout->addRow(mpCardCheckBox);
  pFormLayout->addRow(mpShadowCheckBox);
  pFormLayout->addRow(mpHorizontalLabelsCheckBox);
  pFormLayout->addRow(mpRoundedWiresCheckBox);
  QVBoxLayout *pSettingsLayout = new QVBoxLayout;
  pSettingsLayout->setSpacing(16);
  pSettingsLayout->addWidget(mpPreviewLabel);
  pSettingsLayout->addLayout(pFormLayout);
  pSettingsLayout->addStretch(1);
  QHBoxLayout *pContentsLayout = new QHBoxLayout;
  pContentsLayout->setSpacing(20);
  pContentsLayout->addWidget(mpPresetsListWidget);
  pContentsLayout->addLayout(pSettingsLayout, 1);
  // buttons
  QDialogButtonBox *pButtonBox = new QDialogButtonBox;
  QPushButton *pOkButton = pButtonBox->addButton(Helper::ok, QDialogButtonBox::AcceptRole);
  pOkButton->setDefault(true);
  pButtonBox->addButton(Helper::cancel, QDialogButtonBox::RejectRole);
  connect(pButtonBox, &QDialogButtonBox::accepted, this, &BlockStyleDialog::accept);
  connect(pButtonBox, &QDialogButtonBox::rejected, this, &BlockStyleDialog::reject);
  QVBoxLayout *pMainLayout = new QVBoxLayout;
  pMainLayout->setContentsMargins(20, 16, 20, 16);
  pMainLayout->setSpacing(12);
  pMainLayout->addWidget(pTitleLabel);
  pMainLayout->addWidget(pCaptionLabel);
  pMainLayout->addLayout(pContentsLayout, 1);
  pMainLayout->addWidget(pButtonBox);
  setLayout(pMainLayout);

  showSettings(mOriginalSettings);
  connect(mpPresetsListWidget, &QListWidget::currentItemChanged, this, &BlockStyleDialog::presetChanged);
  // a changed preset stays current so it must be possible to click it again
  connect(mpPresetsListWidget, &QListWidget::itemClicked, this, &BlockStyleDialog::presetChanged);
  foreach (QComboBox *pComboBox, QList<QComboBox*>() << mpPaletteComboBox << mpSheetComboBox << mpPortShapeComboBox) {
    connect(pComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &BlockStyleDialog::settingChanged);
  }
  foreach (QSlider *pSlider, QList<QSlider*>() << mpLineWidthSlider << mpCornerRadiusSlider << mpPortSizeSlider) {
    connect(pSlider, &QSlider::valueChanged, this, &BlockStyleDialog::settingChanged);
  }
  foreach (QCheckBox *pCheckBox, QList<QCheckBox*>() << mpFlatFillsCheckBox << mpCardCheckBox << mpShadowCheckBox << mpHorizontalLabelsCheckBox
                                                     << mpRoundedWiresCheckBox) {
    connect(pCheckBox, &QCheckBox::toggled, this, &BlockStyleDialog::settingChanged);
  }
}

/*!
 * \brief BlockStyleDialog::showSettings
 * Fills the controls.
 * \param settings
 */
void BlockStyleDialog::showSettings(const BlockStyle::Settings &settings)
{
  mUpdating = true;
  mpPaletteComboBox->setCurrentIndex(mpPaletteComboBox->findData(settings.mPalette));
  mpSheetComboBox->setCurrentIndex(mpSheetComboBox->findData(settings.mSheet));
  mpLineWidthSlider->setValue(qRound(settings.mLineWidth * 10));
  mpCornerRadiusSlider->setValue(settings.mCornerRadius);
  mpPortShapeComboBox->setCurrentIndex(mpPortShapeComboBox->findData(settings.mPortShape));
  mpPortSizeSlider->setValue(qRound(settings.mPortSize * 100));
  mpFlatFillsCheckBox->setChecked(settings.mFlatFills);
  mpCardCheckBox->setChecked(settings.mCard);
  mpShadowCheckBox->setChecked(settings.mShadow);
  mpHorizontalLabelsCheckBox->setChecked(settings.mHorizontalLabels);
  mpRoundedWiresCheckBox->setChecked(settings.mRoundedWires);
  for (int i = 0; i < mpPresetsListWidget->count(); ++i) {
    QListWidgetItem *pItem = mpPresetsListWidget->item(i);
    if (pItem->data(Qt::UserRole).toString() == settings.mPreset) {
      mpPresetsListWidget->setCurrentItem(pItem);
    }
  }
  mUpdating = false;
  updatePreview();
}

/*!
 * \brief BlockStyleDialog::updatePreview
 */
void BlockStyleDialog::updatePreview()
{
  const BlockStyle::Settings &settings = BlockStyle::instance()->settings();
  mpPreviewLabel->setPixmap(samplePixmap(settings, QSize(360, 180), devicePixelRatioF()));
  mpShadowCheckBox->setEnabled(settings.mCard);
  mpPortSizeSlider->setEnabled(settings.mPortShape != BlockStyle::OriginalPort);
}

void BlockStyleDialog::presetChanged(QListWidgetItem *pItem)
{
  if (mUpdating || !pItem) {
    return;
  }
  const BlockStyle::Settings settings = BlockStyle::presetSettings(pItem->data(Qt::UserRole).toString());
  BlockStyle::instance()->setSettings(settings);
  showSettings(settings);
}

/*!
 * \brief BlockStyleDialog::settingChanged
 * Any change turns the preset into the custom style unless it is the same as a preset.
 */
void BlockStyleDialog::settingChanged()
{
  if (mUpdating) {
    return;
  }
  BlockStyle::Settings settings;
  settings.mPreset = "custom";
  settings.mPalette = static_cast<BlockStyle::Palette>(mpPaletteComboBox->currentData().toInt());
  settings.mSheet = static_cast<BlockStyle::Sheet>(mpSheetComboBox->currentData().toInt());
  settings.mLineWidth = mpLineWidthSlider->value() / 10.0;
  settings.mCornerRadius = mpCornerRadiusSlider->value();
  settings.mPortShape = static_cast<BlockStyle::PortShape>(mpPortShapeComboBox->currentData().toInt());
  settings.mPortSize = mpPortSizeSlider->value() / 100.0;
  settings.mFlatFills = mpFlatFillsCheckBox->isChecked();
  settings.mCard = mpCardCheckBox->isChecked();
  settings.mShadow = mpShadowCheckBox->isChecked();
  settings.mHorizontalLabels = mpHorizontalLabelsCheckBox->isChecked();
  settings.mRoundedWires = mpRoundedWiresCheckBox->isChecked();
  QListWidgetItem *pPresetItem = nullptr;
  for (int i = 0; i < mpPresetsListWidget->count(); ++i) {
    const QString preset = mpPresetsListWidget->item(i)->data(Qt::UserRole).toString();
    if (settings.isSameLook(BlockStyle::presetSettings(preset))) {
      settings.mPreset = preset;
      pPresetItem = mpPresetsListWidget->item(i);
    }
  }
  BlockStyle::instance()->setSettings(settings);
  mUpdating = true;
  mpPresetsListWidget->setCurrentItem(pPresetItem);
  if (!pPresetItem) {
    mpPresetsListWidget->clearSelection();
  }
  mUpdating = false;
  updatePreview();
}

void BlockStyleDialog::accept()
{
  BlockStyle::instance()->saveSettings();
  QDialog::accept();
}

void BlockStyleDialog::reject()
{
  BlockStyle::instance()->setSettings(mOriginalSettings);
  QDialog::reject();
}

BlockLookDialog::BlockLookDialog(const QList<Element*> &elements, QWidget *pParent)
  : QDialog(pParent)
{
  setWindowTitle(QString("%1 - %2").arg(Helper::applicationName, tr("Block Look")));
  BlockStyle *pBlockStyle = BlockStyle::instance();
  QStringList classNames;
  foreach (Element *pElement, elements) {
    mBlockKeys.append(BlockStyle::blockKey(pElement));
    if (!classNames.contains(pElement->getClassName())) {
      classNames.append(pElement->getClassName());
      mClassKeys.append(BlockStyle::classKey(pElement->getClassName()));
    }
  }
  foreach (const QString &key, mBlockKeys + mClassKeys) {
    mOriginalLooks.insert(key, pBlockStyle->look(key));
  }
  const BlockStyle::Look blockLook = pBlockStyle->look(mBlockKeys.value(0));
  const BlockStyle::Look classLook = pBlockStyle->look(mClassKeys.value(0));
  const bool useClass = blockLook.isEmpty() && !classLook.isEmpty();
  mLook = useClass ? classLook : blockLook;

  QLabel *pTitleLabel = new QLabel(elements.size() == 1 ? elements.first()->getName() : tr("%n blocks", "", elements.size()));
  pTitleLabel->setProperty("role", "title");
  QLabel *pCaptionLabel = new QLabel(tr("Only changes how it is drawn. The model stays the same."));
  pCaptionLabel->setProperty("role", "caption");
  // colors
  QGridLayout *pColorsLayout = new QGridLayout;
  pColorsLayout->setHorizontalSpacing(4);
  pColorsLayout->setVerticalSpacing(10);
  addColorButtons(pColorsLayout, 0, tr("Lines"), QStringList() << "#2563eb" << "#0e8ccb" << "#23925a" << "#b8860b" << "#dd7414" << "#d0432b" << "#a63fd0"
                  << "#7a8699", &mLineColorButtons, &mLook.mLineColor);
  addColorButtons(pColorsLayout, 1, tr("Fill"), QStringList() << "#cfe0ff" << "#c9ecf7" << "#cdeed9" << "#fdf0b8" << "#fddcb8" << "#fbd0c8" << "#ecd2f7"
                  << "#dde2ea", &mFillColorButtons, &mLook.mFillColor);
  // picture
  mpPictureLabel = new QLabel;
  mpPictureLabel->setFixedSize(56, 56);
  mpPictureLabel->setAlignment(Qt::AlignCenter);
  mpPictureLabel->setFrameShape(QFrame::StyledPanel);
  QPushButton *pChoosePictureButton = new QPushButton(tr("Choose picture..."));
  pChoosePictureButton->setAutoDefault(false);
  connect(pChoosePictureButton, &QPushButton::clicked, this, &BlockLookDialog::choosePicture);
  mpRemovePictureButton = new QPushButton(Helper::remove);
  mpRemovePictureButton->setAutoDefault(false);
  connect(mpRemovePictureButton, &QPushButton::clicked, this, &BlockLookDialog::removePicture);
  QHBoxLayout *pPictureLayout = new QHBoxLayout;
  pPictureLayout->setSpacing(8);
  pPictureLayout->addWidget(mpPictureLabel);
  pPictureLayout->addWidget(pChoosePictureButton);
  pPictureLayout->addWidget(mpRemovePictureButton);
  pPictureLayout->addStretch(1);
  pColorsLayout->addWidget(new QLabel(tr("Symbol")), 2, 0);
  pColorsLayout->addLayout(pPictureLayout, 2, 1, 1, -1);
  pColorsLayout->setColumnMinimumWidth(0, 70);
  // scope
  mpBlockRadioButton = new QRadioButton(elements.size() == 1 ? tr("Only this block") : tr("Only these blocks"));
  mpClassRadioButton = new QRadioButton(classNames.size() == 1 ? tr("Every %1 block, in all models").arg(StringHandler::getLastWordAfterDot(classNames.first()))
                                                               : tr("Every block of these types, in all models"));
  mpBlockRadioButton->setChecked(!useClass);
  mpClassRadioButton->setChecked(useClass);
  connect(mpClassRadioButton, &QRadioButton::toggled, this, &BlockLookDialog::applyLook);
  QVBoxLayout *pScopeLayout = new QVBoxLayout;
  pScopeLayout->addWidget(mpBlockRadioButton);
  pScopeLayout->addWidget(mpClassRadioButton);
  QGroupBox *pScopeGroupBox = new QGroupBox(tr("Use this look for"));
  pScopeGroupBox->setLayout(pScopeLayout);
  // buttons
  QDialogButtonBox *pButtonBox = new QDialogButtonBox;
  QPushButton *pOkButton = pButtonBox->addButton(Helper::ok, QDialogButtonBox::AcceptRole);
  pOkButton->setDefault(true);
  pButtonBox->addButton(Helper::cancel, QDialogButtonBox::RejectRole);
  QPushButton *pResetButton = pButtonBox->addButton(tr("Back to normal"), QDialogButtonBox::ResetRole);
  pResetButton->setAutoDefault(false);
  connect(pButtonBox, &QDialogButtonBox::accepted, this, &BlockLookDialog::accept);
  connect(pButtonBox, &QDialogButtonBox::rejected, this, &BlockLookDialog::reject);
  connect(pResetButton, &QPushButton::clicked, this, &BlockLookDialog::resetLook);
  QVBoxLayout *pMainLayout = new QVBoxLayout;
  pMainLayout->setContentsMargins(20, 16, 20, 16);
  pMainLayout->setSpacing(14);
  pMainLayout->addWidget(pTitleLabel);
  pMainLayout->addWidget(pCaptionLabel);
  pMainLayout->addLayout(pColorsLayout);
  pMainLayout->addWidget(pScopeGroupBox);
  pMainLayout->addStretch(1);
  pMainLayout->addWidget(pButtonBox);
  setLayout(pMainLayout);
  updateButtons();
}

/*!
 * \brief colorIcon
 * \param color - an invalid color is drawn as an empty circle with a line through it.
 * \return
 */
static QIcon colorIcon(const QColor &color)
{
  const int size = 44;
  QPixmap pixmap(size, size);
  pixmap.fill(Qt::transparent);
  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(QPen(Style::borderStrongColor(), 2));
  painter.setBrush(color.isValid() ? QBrush(color) : QBrush(Qt::NoBrush));
  painter.drawEllipse(QRectF(3, 3, size - 6, size - 6));
  if (!color.isValid()) {
    painter.setPen(QPen(Style::textMutedColor(), 3));
    painter.drawLine(QPointF(11, size - 11), QPointF(size - 11, 11));
  }
  return QIcon(pixmap);
}

/*!
 * \brief BlockLookDialog::addColorButtons
 * Adds a row with the normal color, the given colors and a button for any other color.
 * \param pLayout
 * \param row
 * \param title
 * \param colors
 * \param pButtons - gets the buttons
 * \param pColor - the color that the buttons change
 */
void BlockLookDialog::addColorButtons(QGridLayout *pLayout, int row, const QString &title, const QStringList &colors, QList<QToolButton*> *pButtons,
                                      QColor *pColor)
{
  pLayout->addWidget(new QLabel(title), row, 0);
  QStringList allColors = colors;
  allColors.prepend(QString());
  int column = 1;
  foreach (const QString &colorName, allColors) {
    const QColor color = colorName.isEmpty() ? QColor() : QColor(colorName);
    QToolButton *pButton = new QToolButton;
    pButton->setProperty("kind", "quiet");
    pButton->setCheckable(true);
    pButton->setIcon(colorIcon(color));
    pButton->setIconSize(QSize(22, 22));
    pButton->setProperty("color", color);
    pButton->setToolTip(color.isValid() ? color.name() : tr("Normal colour"));
    pButton->setAccessibleName(pButton->toolTip());
    connect(pButton, &QToolButton::clicked, this, [this, pColor, color]() {
      *pColor = color;
      applyLook();
    });
    pLayout->addWidget(pButton, row, column++);
    pButtons->append(pButton);
  }
  QToolButton *pMoreButton = new QToolButton;
  pMoreButton->setProperty("kind", "quiet");
  pMoreButton->setText(tr("Other..."));
  connect(pMoreButton, &QToolButton::clicked, this, [this, pColor]() {
    const QColor color = CanvasTools::selectColor(pColor->isValid() ? *pColor : QColor(Qt::white), this);
    if (color.isValid()) {
      *pColor = color;
      applyLook();
    }
  });
  pLayout->addWidget(pMoreButton, row, column);
}

/*!
 * \brief BlockLookDialog::updateButtons
 * Shows the current look in the dialog.
 */
void BlockLookDialog::updateButtons()
{
  foreach (QToolButton *pButton, mLineColorButtons) {
    pButton->setChecked(pButton->property("color").value<QColor>() == mLook.mLineColor);
  }
  foreach (QToolButton *pButton, mFillColorButtons) {
    pButton->setChecked(pButton->property("color").value<QColor>() == mLook.mFillColor);
  }
  const QPixmap picture = mLook.mPicture.isEmpty() ? QPixmap() : BlockStyle::instance()->picture(mLook.mPicture);
  if (picture.isNull()) {
    mpPictureLabel->setText(tr("None"));
  } else {
    QPixmap scaledPicture = picture.scaled(QSize(48, 48) * devicePixelRatioF(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    scaledPicture.setDevicePixelRatio(devicePixelRatioF());
    mpPictureLabel->setPixmap(scaledPicture);
  }
  mpRemovePictureButton->setEnabled(!mLook.mPicture.isEmpty());
}

/*!
 * \brief BlockLookDialog::applyLook
 * Shows the look in the open diagrams.
 */
void BlockLookDialog::applyLook()
{
  BlockStyle *pBlockStyle = BlockStyle::instance();
  const bool useClass = mpClassRadioButton->isChecked();
  // the look of a block wins over the look of its class
  foreach (const QString &key, mBlockKeys) {
    pBlockStyle->setLook(key, useClass ? BlockStyle::Look() : mLook);
  }
  foreach (const QString &key, mClassKeys) {
    pBlockStyle->setLook(key, useClass ? mLook : mOriginalLooks.value(key));
  }
  updateButtons();
}

void BlockLookDialog::restoreLooks()
{
  for (auto it = mOriginalLooks.constBegin(); it != mOriginalLooks.constEnd(); ++it) {
    BlockStyle::instance()->setLook(it.key(), it.value());
  }
}

void BlockLookDialog::choosePicture()
{
  const QString fileName = StringHandler::getOpenFileName(this, QString("%1 - %2").arg(Helper::applicationName, tr("Choose Picture")), nullptr,
                                                          Helper::bitmapFileTypes, nullptr);
  if (fileName.isEmpty()) {
    return;
  }
  QString errorString;
  const QString picture = BlockStyle::importPicture(fileName, &errorString);
  if (picture.isEmpty()) {
    QMessageBox::warning(this, QString("%1 - %2").arg(Helper::applicationName, tr("Choose Picture")), errorString, QMessageBox::Ok);
    return;
  }
  mLook.mPicture = picture;
  applyLook();
}

void BlockLookDialog::removePicture()
{
  mLook.mPicture.clear();
  applyLook();
}

void BlockLookDialog::resetLook()
{
  mLook = BlockStyle::Look();
  applyLook();
}

void BlockLookDialog::accept()
{
  BlockStyle::instance()->saveLooks();
  QDialog::accept();
}

void BlockLookDialog::reject()
{
  restoreLooks();
  QDialog::reject();
}
