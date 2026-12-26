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

#include "BlockStyle.h"
#include "Element/Element.h"
#include "Modeling/LibraryTreeWidget.h"
#include "Modeling/ModelWidgetContainer.h"
#include "Util/Style.h"
#include "Util/Utilities.h"

#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QIcon>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QPainterPath>
#include <QSettings>

static const char *ClassicPreset = "classic";
static const char *SchematicPreset = "schematic";
static const char *ModernPreset = "modern";
static const char *CardPreset = "card";
static const char *BlueprintPreset = "blueprint";
static const char *PrintPreset = "print";
static const char *CustomPreset = "custom";

/*!
 * \brief BlockStyle::Settings::isSameLook
 * Compares everything except the name of the preset.
 * \param settings
 * \return
 */
bool BlockStyle::Settings::isSameLook(const Settings &settings) const
{
  return mPalette == settings.mPalette && qFuzzyCompare(mLineWidth, settings.mLineWidth) && mCornerRadius == settings.mCornerRadius
      && mFlatFills == settings.mFlatFills && mCard == settings.mCard && mShadow == settings.mShadow && mPortShape == settings.mPortShape
      && qFuzzyCompare(mPortSize, settings.mPortSize) && mHorizontalLabels == settings.mHorizontalLabels
      && mRoundedWires == settings.mRoundedWires && mSheet == settings.mSheet;
}

BlockStyle::BlockStyle(QObject *pParent)
  : QObject(pParent)
{
  readSettings();
}

BlockStyle* BlockStyle::instance()
{
  static BlockStyle *pInstance = new BlockStyle(qApp);
  return pInstance;
}

/*!
 * \brief BlockStyle::presets
 * Returns the names under which the presets are stored.
 * \return
 */
QStringList BlockStyle::presets()
{
  return QStringList() << ModernPreset << CardPreset << SchematicPreset << BlueprintPreset << PrintPreset << ClassicPreset;
}

QString BlockStyle::presetName(const QString &preset)
{
  if (preset == ModernPreset) {
    return tr("Modern");
  } else if (preset == CardPreset) {
    return tr("Cards");
  } else if (preset == SchematicPreset) {
    return tr("KiCad schematic");
  } else if (preset == BlueprintPreset) {
    return tr("Blueprint");
  } else if (preset == PrintPreset) {
    return tr("Black and white");
  } else if (preset == ClassicPreset) {
    return tr("Classic");
  }
  return tr("Custom");
}

QString BlockStyle::presetDescription(const QString &preset)
{
  if (preset == ModernPreset) {
    return tr("Clear symbols with a colour for each kind of physics");
  } else if (preset == CardPreset) {
    return tr("Every block on its own rounded card");
  } else if (preset == SchematicPreset) {
    return tr("Green wires, red symbols and teal labels on warm paper");
  } else if (preset == BlueprintPreset) {
    return tr("White lines on a blue sheet");
  } else if (preset == PrintPreset) {
    return tr("Plain lines for papers and prints");
  } else if (preset == ClassicPreset) {
    return tr("Exactly as the library draws them");
  }
  return tr("Your own settings");
}

BlockStyle::Settings BlockStyle::presetSettings(const QString &preset)
{
  Settings settings;
  settings.mPreset = preset;
  if (preset == ClassicPreset) {
    settings.mSheet = LightSheet;
    return settings;
  }
  settings.mPalette = SoftPalette;
  settings.mLineWidth = 1.5;
  settings.mCornerRadius = 8;
  settings.mFlatFills = true;
  settings.mPortShape = SquarePort;
  settings.mPortSize = 0.7;
  settings.mHorizontalLabels = true;
  settings.mRoundedWires = true;
  if (preset == CardPreset) {
    settings.mCard = true;
    settings.mShadow = true;
    settings.mCornerRadius = 14;
    settings.mPortShape = CirclePort;
    settings.mPortSize = 0.8;
  } else if (preset == SchematicPreset) {
    settings.mSheet = LightSheet;
    settings.mCornerRadius = 0;
    settings.mRoundedWires = false;
    settings.mPortShape = CirclePort;
    settings.mLineWidth = 1.4;
  } else if (preset == BlueprintPreset) {
    settings.mPalette = MonoPalette;
    settings.mLineWidth = 1.3;
    settings.mCornerRadius = 0;
    settings.mRoundedWires = false;
    settings.mSheet = BlueprintSheet;
  } else if (preset == PrintPreset) {
    settings.mPalette = MonoPalette;
    settings.mLineWidth = 1.3;
    settings.mCornerRadius = 0;
    settings.mRoundedWires = false;
    settings.mPortShape = CirclePort;
    settings.mPortSize = 0.6;
    settings.mSheet = LightSheet;
  }
  return settings;
}

/*!
 * \brief BlockStyle::setSettings
 * Shows the style in all open diagrams.
 * \param settings
 */
void BlockStyle::setSettings(const Settings &settings)
{
  mSettings = settings;
  emit changed();
}

void BlockStyle::readSettings()
{
  QSettings *pSettings = Utilities::getApplicationSettings();
  const QString preset = pSettings->value("blockStyle/preset", ModernPreset).toString();
  mSettings = presetSettings(presets().contains(preset) ? preset : QString(ModernPreset));
  if (preset == CustomPreset) {
    const Settings defaults = mSettings;
    mSettings.mPreset = CustomPreset;
    mSettings.mPalette = static_cast<Palette>(qBound(0, pSettings->value("blockStyle/palette", defaults.mPalette).toInt(), int(MonoPalette)));
    mSettings.mLineWidth = qBound(0.5, pSettings->value("blockStyle/lineWidth", defaults.mLineWidth).toDouble(), 4.0);
    mSettings.mCornerRadius = qBound(0, pSettings->value("blockStyle/cornerRadius", defaults.mCornerRadius).toInt(), 40);
    mSettings.mFlatFills = pSettings->value("blockStyle/flatFills", defaults.mFlatFills).toBool();
    mSettings.mCard = pSettings->value("blockStyle/card", defaults.mCard).toBool();
    mSettings.mShadow = pSettings->value("blockStyle/shadow", defaults.mShadow).toBool();
    mSettings.mPortShape = static_cast<PortShape>(qBound(0, pSettings->value("blockStyle/portShape", defaults.mPortShape).toInt(), int(CirclePort)));
    mSettings.mPortSize = qBound(0.4, pSettings->value("blockStyle/portSize", defaults.mPortSize).toDouble(), 1.4);
    mSettings.mHorizontalLabels = pSettings->value("blockStyle/horizontalLabels", defaults.mHorizontalLabels).toBool();
    mSettings.mRoundedWires = pSettings->value("blockStyle/roundedWires", defaults.mRoundedWires).toBool();
    mSettings.mSheet = static_cast<Sheet>(qBound(0, pSettings->value("blockStyle/sheet", defaults.mSheet).toInt(), int(BlueprintSheet)));
  }
  const QJsonObject looks = QJsonDocument::fromJson(pSettings->value("blockStyle/looks").toByteArray()).object();
  for (auto it = looks.constBegin(); it != looks.constEnd(); ++it) {
    const QJsonObject object = it.value().toObject();
    Look look;
    if (object.contains("line")) {
      look.mLineColor = QColor(object.value("line").toString());
    }
    if (object.contains("fill")) {
      look.mFillColor = QColor(object.value("fill").toString());
    }
    look.mPicture = object.value("picture").toString();
    if (!look.isEmpty()) {
      mLooks.insert(it.key(), look);
    }
  }
}

void BlockStyle::saveSettings()
{
  QSettings *pSettings = Utilities::getApplicationSettings();
  pSettings->setValue("blockStyle/preset", mSettings.mPreset);
  pSettings->setValue("blockStyle/palette", int(mSettings.mPalette));
  pSettings->setValue("blockStyle/lineWidth", mSettings.mLineWidth);
  pSettings->setValue("blockStyle/cornerRadius", mSettings.mCornerRadius);
  pSettings->setValue("blockStyle/flatFills", mSettings.mFlatFills);
  pSettings->setValue("blockStyle/card", mSettings.mCard);
  pSettings->setValue("blockStyle/shadow", mSettings.mShadow);
  pSettings->setValue("blockStyle/portShape", int(mSettings.mPortShape));
  pSettings->setValue("blockStyle/portSize", mSettings.mPortSize);
  pSettings->setValue("blockStyle/horizontalLabels", mSettings.mHorizontalLabels);
  pSettings->setValue("blockStyle/roundedWires", mSettings.mRoundedWires);
  pSettings->setValue("blockStyle/sheet", int(mSettings.mSheet));
  emit settingsSaved();
}

/*!
 * \brief BlockStyle::blockKey
 * The key of the look of one block in one model.
 * \param pElement
 * \return
 */
QString BlockStyle::blockKey(const Element *pElement)
{
  GraphicsView *pGraphicsView = const_cast<Element*>(pElement)->getGraphicsView();
  LibraryTreeItem *pLibraryTreeItem = pGraphicsView->getModelWidget()->getLibraryTreeItem();
  return QString("block:%1|%2").arg(pLibraryTreeItem ? pLibraryTreeItem->getNameStructure() : QString(), pElement->getName());
}

/*!
 * \brief BlockStyle::classKey
 * The key of the look of all blocks of a class.
 * \param className
 * \return
 */
QString BlockStyle::classKey(const QString &className)
{
  return QString("class:%1").arg(className);
}

void BlockStyle::setLook(const QString &key, const Look &look)
{
  if (look.isEmpty()) {
    mLooks.remove(key);
  } else {
    mLooks.insert(key, look);
  }
  emit changed();
}

void BlockStyle::saveLooks()
{
  QJsonObject looks;
  for (auto it = mLooks.constBegin(); it != mLooks.constEnd(); ++it) {
    QJsonObject object;
    if (it.value().mLineColor.isValid()) {
      object.insert("line", it.value().mLineColor.name());
    }
    if (it.value().mFillColor.isValid()) {
      object.insert("fill", it.value().mFillColor.name());
    }
    if (!it.value().mPicture.isEmpty()) {
      object.insert("picture", it.value().mPicture);
    }
    looks.insert(it.key(), object);
  }
  Utilities::getApplicationSettings()->setValue("blockStyle/looks", QJsonDocument(looks).toJson(QJsonDocument::Compact));
}

/*!
 * \brief BlockStyle::lookFor
 * Returns the look of the block, the look of its class or null.
 * \param pRootElement
 * \return
 */
const BlockStyle::Look *BlockStyle::lookFor(Element *pRootElement) const
{
  if (mLooks.isEmpty() || !pRootElement) {
    return nullptr;
  }
  auto it = mLooks.constFind(blockKey(pRootElement));
  if (it == mLooks.constEnd()) {
    it = mLooks.constFind(classKey(pRootElement->getClassName()));
  }
  return it == mLooks.constEnd() ? nullptr : &it.value();
}

/*!
 * \brief BlockStyle::importPicture
 * Copies the picture next to the settings so that it is still found when the original is moved.
 * \param fileName
 * \param pErrorString
 * \return the file name of the copy or an empty string.
 */
QString BlockStyle::importPicture(const QString &fileName, QString *pErrorString)
{
  QFile file(fileName);
  if (!file.open(QIODevice::ReadOnly)) {
    *pErrorString = file.errorString();
    return QString();
  }
  const QByteArray contents = file.readAll();
  file.close();
  QImageReader imageReader(fileName);
  if (!imageReader.canRead()) {
    *pErrorString = tr("The file is not a picture that can be shown.");
    return QString();
  }
  const QDir directory(QFileInfo(Utilities::getApplicationSettings()->fileName()).absoluteDir().filePath("block-pictures"));
  if (!directory.mkpath(".")) {
    *pErrorString = tr("The folder %1 could not be created.").arg(QDir::toNativeSeparators(directory.absolutePath()));
    return QString();
  }
  const QString hash = QString::fromLatin1(QCryptographicHash::hash(contents, QCryptographicHash::Sha1).toHex().left(16));
  const QString copyName = directory.filePath(QString("%1.%2").arg(hash, QFileInfo(fileName).suffix().toLower()));
  if (!QFile::exists(copyName) && !QFile::copy(fileName, copyName)) {
    *pErrorString = tr("The picture could not be copied to %1.").arg(QDir::toNativeSeparators(directory.absolutePath()));
    return QString();
  }
  return copyName;
}

const QPixmap &BlockStyle::picture(const QString &fileName) const
{
  auto it = mPictures.constFind(fileName);
  if (it == mPictures.constEnd()) {
    it = mPictures.insert(fileName, QIcon(fileName).pixmap(QSize(512, 512), 1.0));
  }
  return it.value();
}

/*!
 * \brief BlockStyle::isStyled
 * Returns true if the graphics that are painted right now use the style.\n
 * Exported and printed diagrams use it as well, always on a light sheet.
 * \param pGraphicsView
 * \return
 */
bool BlockStyle::isStyled(GraphicsView *pGraphicsView) const
{
  if (!pGraphicsView || mSettings.mPreset == ClassicPreset) {
    return false;
  }
  return pGraphicsView->isDiagramView() || pGraphicsView->isIconView() || pGraphicsView->isRenderingLibraryPixmap();
}

/*!
 * \brief BlockStyle::isDark
 * Returns true if the graphics are painted on a dark background.
 * \param pGraphicsView
 * \return
 */
bool BlockStyle::isDark(GraphicsView *pGraphicsView) const
{
  if (!isStyled(pGraphicsView)) {
    return false;
  }
  if (pGraphicsView->isRenderingLibraryPixmap()) {
    return Style::isDarkMode();
  }
  return pGraphicsView->isPaintingViewport() && isDarkSheet(mSettings);
}

bool BlockStyle::isDarkSheet(const Settings &settings)
{
  switch (settings.mSheet) {
    case LightSheet:
      return false;
    case DarkSheet:
    case BlueprintSheet:
      return true;
    case AutomaticSheet:
    default:
      return Style::isDarkMode();
  }
}

QColor BlockStyle::sheetColor(const Settings &settings)
{
  if (settings.mPreset == SchematicPreset) return QColor("#f5f4ef");
  if (settings.mSheet == BlueprintSheet) {
    return QColor("#163a5f");
  } else if (isDarkSheet(settings)) {
    return QColor("#20252e");
  }
  return settings.mCard ? QColor("#f5f7fa") : QColor(Qt::white);
}

/*!
 * \brief BlockStyle::surroundColor
 * The color of the area around the sheet.
 * \param settings
 * \return
 */
QColor BlockStyle::surroundColor(const Settings &settings)
{
  if (settings.mSheet == BlueprintSheet) {
    return QColor("#123252");
  } else if (isDarkSheet(settings)) {
    return QColor("#1a1e25");
  }
  return QColor("#e9edf3");
}

QColor BlockStyle::gridColor(const Settings &settings)
{
  if (settings.mPreset == SchematicPreset) return QColor("#a19d93");
  if (settings.mSheet == BlueprintSheet) {
    return QColor("#5f8ab5");
  } else if (isDarkSheet(settings)) {
    return QColor("#566072");
  }
  return QColor("#b4bfce");
}

QColor BlockStyle::cardColor(const Settings &settings, bool dark)
{
  if (!dark) {
    return Qt::white;
  }
  return settings.mSheet == BlueprintSheet ? QColor("#1c4670") : QColor("#2c333f");
}

QColor BlockStyle::cardBorderColor(const Settings &settings, bool dark)
{
  if (!dark) {
    return settings.mPalette == MonoPalette ? QColor("#4a5360") : QColor("#c5cedb");
  }
  return settings.mSheet == BlueprintSheet ? QColor("#a9c8e6") : QColor("#4a5464");
}

/*!
 * \brief isNeutral
 * Returns true for black, white and the grays between them.
 */
static bool isNeutral(const QColor &color)
{
  return qMax(color.red(), qMax(color.green(), color.blue())) - qMin(color.red(), qMin(color.green(), color.blue())) < 24;
}

/*!
 * \brief BlockStyle::lineColor
 * Returns the color a line is painted with. The library uses the same few colors for each kind of physics.
 * \param color - the color of the annotation
 * \param settings
 * \param dark - true if the line is painted on a dark background
 * \return
 */
QColor BlockStyle::lineColor(const QColor &color, const Settings &settings, bool dark)
{
  if (settings.mPreset == SchematicPreset) return QColor("#840000");
  const qreal lightness = color.lightnessF();
  if (settings.mPalette == MonoPalette) {
    if (lightness > 0.9) {
      return cardColor(settings, dark);
    }
    return dark ? QColor("#e8f1fa") : QColor("#20262f");
  }
  if (settings.mPalette == SoftPalette) {
    struct DomainColor {QRgb mOriginal; const char *mpLight; const char *mpDark;};
    static const DomainColor domainColors[] = {
      {qRgb(0, 0, 255), "#2563eb", "#7fb0ff"},   // electrical
      {qRgb(0, 0, 127), "#3b4d9b", "#a3b5f2"},   // signals
      {qRgb(191, 0, 0), "#d0432b", "#ff8f78"},   // heat
      {qRgb(0, 127, 0), "#23925a", "#6fd49b"},   // translational mechanics
      {qRgb(255, 0, 255), "#a63fd0", "#df97f5"}, // logical signals
      {qRgb(255, 127, 0), "#dd7414", "#ffb36b"}, // magnetic, integer signals
      {qRgb(0, 127, 255), "#0e8ccb", "#67c6f5"}, // fluid
      {qRgb(0, 0, 0), "#2b3240", "#d7dde8"}
    };
    for (const DomainColor &domainColor : domainColors) {
      if (color.rgb() == domainColor.mOriginal) {
        return QColor(dark ? domainColor.mpDark : domainColor.mpLight);
      }
    }
  }
  if (!dark) {
    return color;
  }
  if (isNeutral(color)) {
    return lightness > 0.97 ? cardColor(settings, dark) : QColor::fromHslF(0.6, 0.12, qBound(0.4, 1.0 - 0.75 * lightness, 0.88));
  }
  return QColor::fromHslF(qMax(0.0, double(color.hslHueF())), color.hslSaturationF() * 0.9, qMax(0.68, lightness));
}

/*!
 * \brief BlockStyle::fillColor
 * Returns the color an area is filled with.
 * \param color - the color of the annotation
 * \param settings
 * \param dark - true if the area is painted on a dark background
 * \return
 */
QColor BlockStyle::fillColor(const QColor &color, const Settings &settings, bool dark)
{
  if (settings.mPreset == SchematicPreset) return color.lightnessF() > 0.4 ? QColor("#ffffc2") : QColor("#840000");
  const qreal lightness = color.lightnessF();
  if (settings.mPalette == MonoPalette) {
    return lightness > 0.45 ? cardColor(settings, dark) : lineColor(color, settings, dark);
  }
  if (!dark) {
    if (settings.mPalette == OriginalPalette || isNeutral(color)) {
      return color;
    }
    // the colors that stand for a kind of physics match the lines
    return lightness > 0.6 ? color : lineColor(color, settings, dark);
  }
  if (isNeutral(color)) {
    return lightness > 0.97 ? cardColor(settings, dark) : QColor::fromHslF(0.6, 0.12, 0.24 + (1.0 - lightness) * 0.5);
  }
  if (lightness > 0.72) {
    return QColor::fromHslF(qMax(0.0, double(color.hslHueF())), color.hslSaturationF() * 0.45, 0.3);
  }
  return lineColor(color, settings, dark);
}

/*!
 * \brief BlockStyle::textColor
 * Returns the color of a text. The library writes the names in the blue of the electrical lines, they are easier to read as plain text.
 * \param color - the color of the annotation
 * \param settings
 * \param dark - true if the text is painted on a dark background
 * \return
 */
QColor BlockStyle::textColor(const QColor &color, const Settings &settings, bool dark)
{
  if (settings.mPreset == SchematicPreset) return QColor("#006464");
  if (settings.mPalette == SoftPalette) {
    if (color.rgb() == qRgb(0, 0, 255)) {
      return dark ? QColor("#e6eaf0") : QColor("#1c2430");
    } else if (color.rgb() == qRgb(0, 0, 0)) {
      return dark ? QColor("#a9b4c4") : QColor("#5b6778");
    }
  }
  return lineColor(color, settings, dark);
}

/*!
 * \brief BlockStyle::drawCard
 * \param painter
 * \param rect
 * \param radius
 * \param fillColor
 * \param borderColor
 * \param shadow
 */
void BlockStyle::drawCard(QPainter *painter, const QRectF &rect, qreal radius, const QColor &fillColor, const QColor &borderColor, bool shadow)
{
  // the shadow always falls down on the screen, also for a rotated block
  const QTransform transform = painter->worldTransform();
  QPainterPath path;
  path.addRoundedRect(rect, radius, radius);
  painter->save();
  painter->setRenderHint(QPainter::Antialiasing);
  if (shadow) {
    const QPainterPath mappedPath = transform.map(path);
    const qreal size = qBound(1.0, mappedPath.boundingRect().height() / 30.0, 4.0);
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(10, 20, 40, 22));
    for (int i = 1; i <= 3; ++i) {
      painter->setWorldTransform(QTransform::fromTranslate(0, i * size * 0.6));
      painter->drawPath(mappedPath);
    }
    painter->setWorldTransform(transform);
  }
  QPen pen(borderColor, 1);
  pen.setCosmetic(true);
  painter->setPen(pen);
  painter->setBrush(fillColor);
  painter->drawPath(path);
  painter->restore();
}

/*!
 * \brief BlockStyle::drawSample
 * Draws a small circuit that shows what the settings do.
 * \param painter
 * \param rect
 * \param settings
 */
void BlockStyle::drawSample(QPainter *painter, const QRectF &rect, const Settings &settings)
{
  const bool classic = settings.mPreset == ClassicPreset;
  const bool dark = isDarkSheet(settings);
  auto line = [&](const QColor &color) { return classic ? color : lineColor(color, settings, dark); };
  auto fill = [&](const QColor &color) { return classic ? color : fillColor(color, settings, dark); };
  painter->save();
  painter->setRenderHint(QPainter::Antialiasing);
  painter->setClipRect(rect, Qt::IntersectClip);
  painter->fillRect(rect, sheetColor(settings));
  // the sample is drawn in a coordinate system of 400 x 200 units
  const qreal scale = qMin(rect.width() / 400.0, rect.height() / 200.0);
  painter->translate(rect.center());
  painter->scale(scale, scale);
  const qreal penWidth = settings.mLineWidth * qBound(0.8, scale * 2.0, 1.4);
  auto setPen = [&](const QColor &color) {
    QPen pen(color, penWidth);
    pen.setCosmetic(true);
    pen.setCapStyle(classic ? Qt::FlatCap : Qt::RoundCap);
    pen.setJoinStyle(settings.mRoundedWires ? Qt::RoundJoin : Qt::MiterJoin);
    painter->setPen(pen);
  };
  const QColor electrical(0, 0, 255);
  const QColor heat(191, 0, 0);
  const QRectF resistor(-130, -50, 100, 100);
  const QRectF heatCapacitor(50, -50, 100, 100);
  if (settings.mCard) {
    drawCard(painter, resistor, settings.mCornerRadius / 2.0, cardColor(settings, dark), cardBorderColor(settings, dark), settings.mShadow);
    drawCard(painter, heatCapacitor, settings.mCornerRadius / 2.0, cardColor(settings, dark), cardBorderColor(settings, dark), settings.mShadow);
  }
  // wires
  painter->setBrush(Qt::NoBrush);
  const qreal bend = settings.mRoundedWires ? 14 : 0;
  auto drawWire = [&](const QColor &color, const QPointF &from, const QPointF &corner, const QPointF &to) {
    setPen(line(color));
    QPainterPath path(from);
    const QLineF first(corner, from);
    const QLineF second(corner, to);
    path.lineTo(first.pointAt(bend / first.length()));
    path.quadTo(corner, second.pointAt(bend / second.length()));
    path.lineTo(to);
    painter->drawPath(path);
  };
  drawWire(electrical, QPointF(-200, 80), QPointF(-165, 80), QPointF(-165, 0));
  drawWire(electrical, QPointF(-165, 0), QPointF(-150, 0), QPointF(-130, 0));
  drawWire(electrical, QPointF(-30, 0), QPointF(5, 0), QPointF(5, 100));
  drawWire(heat, QPointF(100, 50), QPointF(100, 80), QPointF(200, 80));
  // resistor
  setPen(line(electrical));
  painter->drawLine(QPointF(-130, 0), QPointF(-115, 0));
  painter->drawLine(QPointF(-45, 0), QPointF(-30, 0));
  painter->setBrush(fill(Qt::white));
  painter->drawRoundedRect(QRectF(-115, -14, 70, 28), settings.mCornerRadius / 2.0, settings.mCornerRadius / 2.0);
  // heat capacitor
  setPen(line(QColor(160, 160, 164)));
  const QRectF bodyRect(68, -26, 64, 52);
  if (settings.mFlatFills || settings.mPalette == MonoPalette) {
    painter->setBrush(fill(QColor(192, 192, 192)));
  } else {
    QRadialGradient gradient(bodyRect.center(), 40);
    gradient.setColorAt(0, fill(QColor(230, 230, 230)));
    gradient.setColorAt(1, line(QColor(128, 128, 128)));
    painter->setBrush(gradient);
  }
  painter->drawEllipse(bodyRect);
  setPen(line(heat));
  painter->drawLine(QPointF(100, 26), QPointF(100, 50));
  // ports
  auto drawPort = [&](const QPointF &center, const QColor &color, bool filled) {
    const qreal radius = 8 * settings.mPortSize;
    setPen(line(color));
    painter->setBrush(filled ? line(color) : (classic ? QColor(Qt::white) : sheetColor(settings)));
    const QRectF portRect(center.x() - radius, center.y() - radius, 2 * radius, 2 * radius);
    if (settings.mPortShape == CirclePort) {
      painter->drawEllipse(portRect);
    } else {
      painter->drawRect(portRect);
    }
  };
  drawPort(QPointF(-130, 0), electrical, true);
  drawPort(QPointF(-30, 0), electrical, false);
  drawPort(QPointF(100, 50), heat, true);
  // names
  QFont font = painter->font();
  font.setPixelSize(17);
  painter->setFont(font);
  painter->setPen(classic ? electrical : textColor(electrical, settings, dark));
  painter->drawText(QRectF(-150, -48, 140, 28), Qt::AlignCenter, "resistor");
  painter->drawText(QRectF(30, -48, 140, 24), Qt::AlignCenter, "mass");
  painter->restore();
}
