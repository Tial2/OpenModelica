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

/*
 * @author Adeel Asghar <adeel.asghar@liu.se>
 */

#include <cmath>
#include <functional>
#include <iostream>
#include <limits>
#include "TextAnnotation.h"
#include "Modeling/Commands.h"
#include "Plotting/VariablesWidget.h"
#include "Options/OptionsDialog.h"
#include "Util/BlockStyle.h"
#include "OMPlot.h"

/*!
 * \class TextAnnotation
 * \brief Draws the text shapes.
 */
/*!
 * \brief TextAnnotation::TextAnnotation
 * \param annotation - text annotation string.
 * \param inheritedShape
 * \param pGraphicsView - pointer to GraphicsView
 */
TextAnnotation::TextAnnotation(QString annotation, GraphicsView *pGraphicsView)
  : ShapeAnnotation(false, pGraphicsView, 0)
{
  mpElement = 0;
  mpOriginItem = new OriginItem(this);
  mpOriginItem->setPassive();
  // set the default values
  GraphicItem::setDefaults();
  FilledShape::setDefaults();
  ShapeAnnotation::setDefaults();
  // set users default value by reading the settings file.
  ShapeAnnotation::setUserDefaults();
  parseShapeAnnotation(annotation);
  setShapeFlags(true);
}

TextAnnotation::TextAnnotation(ModelInstance::Text *pText, bool inherited, GraphicsView *pGraphicsView)
  : ShapeAnnotation(inherited, pGraphicsView, 0)
{
  mpElement = 0;
  mpOriginItem = new OriginItem(this);
  mpOriginItem->setPassive();
  mpText = pText;
  // set the default values
  GraphicItem::setDefaults();
  FilledShape::setDefaults();
  ShapeAnnotation::setDefaults();
  // set users default value by reading the settings file.
  ShapeAnnotation::setUserDefaults();
  parseShapeAnnotation();
  setShapeFlags(true);
}

TextAnnotation::TextAnnotation(ModelInstance::Text *pText, Element *pParent)
  : ShapeAnnotation(pParent), mpElement(pParent)
{
  mpOriginItem = 0;
  mpText = pText;
  // set the default values
  GraphicItem::setDefaults();
  FilledShape::setDefaults();
  ShapeAnnotation::setDefaults();
  // set users default value by reading the settings file.
  ShapeAnnotation::setUserDefaults();
  parseShapeAnnotation();
  applyTransformation();
}

TextAnnotation::TextAnnotation(ShapeAnnotation *pShapeAnnotation, Element *pParent)
  : ShapeAnnotation(pParent), mpElement(pParent)
{
  mpOriginItem = 0;
  updateShape(pShapeAnnotation);
  initUpdateTextString();
  applyTransformation();
}

TextAnnotation::TextAnnotation(Element *pParent)
  : ShapeAnnotation(pParent), mpElement(pParent)
{
  mpOriginItem = 0;
  // set the default values
  GraphicItem::setDefaults();
  FilledShape::setDefaults();
  ShapeAnnotation::setDefaults();
  // give a reasonable size to default element text
  mExtent.replace(0, QPointF(-100, -50));
  mExtent.replace(1, QPointF(100, 50));
  setTextString("%name");
  initUpdateTextString();
  setPos(mOrigin);
  setRotation(mRotation);
}

TextAnnotation::TextAnnotation(QString annotation, LineAnnotation *pLineAnnotation)
  : ShapeAnnotation(pLineAnnotation)
{
  mpElement = 0;
  mpOriginItem = 0;
  // set the default values
  GraphicItem::setDefaults();
  FilledShape::setDefaults();
  ShapeAnnotation::setDefaults();
  parseShapeAnnotation(annotation);
  updateTextString();
  /* From Modelica Spec 33revision1,
   * The extent of the Text is interpreted relative to either the first point of the Line, in the case of immediate=false,
   * or the last point (immediate=true).
   */
  if (pLineAnnotation->getPoints().size() > 0) {
    if (pLineAnnotation->getImmediate()) {
      setPos(pLineAnnotation->getPoints().at(pLineAnnotation->getPoints().size() - 1));
    } else {
      setPos(pLineAnnotation->getPoints().at(0));
    }
  }
}

TextAnnotation::TextAnnotation(ModelInstance::Text *pText, LineAnnotation *pLineAnnotation)
  : ShapeAnnotation(pLineAnnotation)
{
  mpElement = 0;
  mpOriginItem = 0;
  mpText = pText;
  // set the default values
  GraphicItem::setDefaults();
  FilledShape::setDefaults();
  ShapeAnnotation::setDefaults();
  parseShapeAnnotation();
  updateTextString();
  /* From Modelica Spec 33revision1,
   * The extent of the Text is interpreted relative to either the first point of the Line, in the case of immediate=false,
   * or the last point (immediate=true).
   */
  if (pLineAnnotation->getPoints().size() > 0) {
    if (pLineAnnotation->getImmediate()) {
      setPos(pLineAnnotation->getPoints().at(pLineAnnotation->getPoints().size() - 1));
    } else {
      setPos(pLineAnnotation->getPoints().at(0));
    }
  }
}

/*!
 * \brief TextAnnotation::TextAnnotation
 * Used by OMSimulator FMU ModelWidget\n
 * We always make this shape as inherited shape since its not allowed to be modified.
 * \param pGraphicsView
 */
TextAnnotation::TextAnnotation(GraphicsView *pGraphicsView)
  : ShapeAnnotation(true, pGraphicsView, 0)
{
  mpElement = 0;
  mpOriginItem = 0;
  // set the default values
  GraphicItem::setDefaults();
  FilledShape::setDefaults();
  ShapeAnnotation::setDefaults();
  // give a reasonable size
  mExtent.replace(0, QPointF(-100, 20));
  mExtent.replace(1, QPointF(100, -20));
  setTextString("%name");
  initUpdateTextString();
  setPos(mOrigin);
  setRotation(mRotation);
  setShapeFlags(true);
}

/*!
 * \brief TextAnnotation::parseShapeAnnotation
 * Parses the text annotation string
 * \param annotation - text annotation string.
 */
void TextAnnotation::parseShapeAnnotation(QString annotation)
{
  GraphicItem::parseShapeAnnotation(annotation);
  FilledShape::parseShapeAnnotation(annotation);
  // parse the shape to get the list of attributes of Text.
  QStringList list = StringHandler::getStrings(annotation);
  if (list.size() < 15) {
    return;
  }
  // 9th item of the list contains the extent points
  mExtent.parse(list.at(8));
  // 10th item of the list contains the textString.
  mTextString.parse(list.at(9));
  mOriginalTextString = mTextString;
  initUpdateTextString();

  // 11th item of the list contains the fontSize.
  mFontSize.parse(list.at(10));
  // 12th item of the list contains the optional textColor, {-1, -1, -1} if not set
  if (!list.at(11).contains("-1")) {
    mLineColor.parse(list.at(11));
  }
  // 13th item of the list contains the font name.
  const QString fontName = list.at(12);
  if (!StringHandler::removeFirstLastQuotes(fontName).isEmpty()) {
    mFontName.parse(fontName);
  }
  // 14th item of the list contains the text styles.
  QStringList textStyles = StringHandler::getStrings(StringHandler::removeFirstLastCurlBrackets(stripDynamicSelect(list.at(13))));
  foreach (QString textStyle, textStyles) {
    if (textStyle == "TextStyle.Bold") {
      mTextStyles.append(StringHandler::TextStyleBold);
    } else if (textStyle == "TextStyle.Italic") {
      mTextStyles.append(StringHandler::TextStyleItalic);
    } else if (textStyle == "TextStyle.UnderLine") {
      mTextStyles.append(StringHandler::TextStyleUnderLine);
    }
  }
  // 15th item of the list contains the text alignment.
  QString horizontalAlignment = StringHandler::removeFirstLastQuotes(stripDynamicSelect(list.at(14)));
  if (horizontalAlignment == "TextAlignment.Left") {
    mHorizontalAlignment = StringHandler::TextAlignmentLeft;
  } else if (horizontalAlignment == "TextAlignment.Center") {
    mHorizontalAlignment = StringHandler::TextAlignmentCenter;
  } else if (horizontalAlignment == "TextAlignment.Right") {
    mHorizontalAlignment = StringHandler::TextAlignmentRight;
  }
}

void TextAnnotation::parseShapeAnnotation()
{
  GraphicsView *pGraphicsView = getContainingGraphicsView();
  GraphicItem::parseShapeAnnotation(mpText, pGraphicsView);
  FilledShape::parseShapeAnnotation(mpText, pGraphicsView);

  mExtent = mpText->getExtent();
  mExtent.evaluate(pGraphicsView->getModelWidget()->getModelInstance());
  mTextString = mpText->getTextString();
  mTextString.evaluate(pGraphicsView->getModelWidget()->getModelInstance());
  mOriginalTextString = mTextString;
  initUpdateTextString();

  mFontSize = mpText->getFontSize();
  mFontSize.evaluate(pGraphicsView->getModelWidget()->getModelInstance());
  if (mpText->getTextColor().isValid()) {
    mLineColor = mpText->getTextColor();
    mLineColor.evaluate(pGraphicsView->getModelWidget()->getModelInstance());
  }
  if (!mpText->getFontName().isEmpty()) {
    mFontName = mpText->getFontName();
    mFontName.evaluate(pGraphicsView->getModelWidget()->getModelInstance());
  }
  mTextStyles = mpText->getTextStyle();
  mTextStyles.evaluate(pGraphicsView->getModelWidget()->getModelInstance());
  mHorizontalAlignment = mpText->getHorizontalAlignment();
  mHorizontalAlignment.evaluate(pGraphicsView->getModelWidget()->getModelInstance());
}

/*!
 * \brief TextAnnotation::boundingRect
 * Defines the bounding rectangle of the shape.
 * \return bounding rectangle
 */
QRectF TextAnnotation::boundingRect() const
{
  return shape().boundingRect();
}

/*!
 * \brief TextAnnotation::shape
 * Defines the shape path
 * \return shape path
 */
QPainterPath TextAnnotation::shape() const
{
  QPainterPath path;
  path.addRect(getBoundingRect());
  return path;
}

/*!
 * \brief TextAnnotation::paint
 * Reimplementation of QGraphicsItem::paint.
 * \param painter
 * \param option
 * \param widget
 */
void TextAnnotation::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
  Q_UNUSED(option);
  Q_UNUSED(widget);
  //! @note We don't show text annotation that contains % for Library Icons or if it is too long.
  if (mpGraphicsView && mpGraphicsView->isRenderingLibraryPixmap()) {
    if (mOriginalTextString.contains("%") || mOriginalTextString.length() > OptionsDialog::instance()->getGeneralSettingsPage()->getLibraryIconTextLengthSpinBox()->value()) {
      return;
    }
  } else if (mpElement && mpElement->getGraphicsView()->isRenderingLibraryPixmap()) {
    return;
  }
  if (mVisible) {
    // state machine visualization
    // text annotation on a element
    if (mpElement && mpElement->getGraphicsView()->isVisualizationView()
        && (mpElement->getModel() && mpElement->getModel()->getAnnotation()->isState())) {
      if (mpElement->isActiveState()) {
        painter->setOpacity(1.0);
      } else {
        painter->setOpacity(0.2);
      }
    }
    // text annotation on a transition
    LineAnnotation *pTransitionLineAnnotation = dynamic_cast<LineAnnotation*>(parentItem());
    if (pTransitionLineAnnotation && pTransitionLineAnnotation->isTransition()
        && pTransitionLineAnnotation->getGraphicsView() && pTransitionLineAnnotation->getGraphicsView()->isVisualizationView()) {
      if (pTransitionLineAnnotation->isActiveState()) {
        painter->setOpacity(1.0);
      } else {
        painter->setOpacity(0.2);
      }
    }
    drawAnnotation(painter);
  }
}

/*!
 * \brief TextAnnotation::isTooSmall
 * Returns true if the label of a block should not be drawn at the current zoom. The names stay longer than the parameters.
 * \param fontSize - the size that fits the height of the text extent
 * \return
 */
bool TextAnnotation::isTooSmall(qreal fontSize) const
{
  return fontSize < (mOriginalTextString.contains("%name") ? 2.0 : 3.5);
}

/*!
 * \brief TextAnnotation::drawHorizontally
 * Draws the text of a block that is rotated by 90 degrees so that it can be read without turning the head.\n
 * The text stays on its side of the block and grows away from it. Several texts on one side are stacked.
 * \param painter
 * \param painterTransform
 * \return false if the text is drawn as usual.
 */
bool TextAnnotation::drawHorizontally(QPainter *painter, const QTransform &painterTransform)
{
  if (!mpElement || !BlockStyle::instance()->settings().mHorizontalLabels || !isStyled()) {
    return false;
  }
  const qreal epsilon = 0.001 * (qAbs(painterTransform.m12()) + qAbs(painterTransform.m21()));
  if (qAbs(painterTransform.m11()) >= epsilon || qAbs(painterTransform.m22()) >= epsilon) {
    return false;
  }
  Element *pRootElement = mpElement->getRootParentElement();
  if (!pRootElement || pRootElement->isConnector() || pRootElement != mpElement->getPortOrRootElement()) {
    return false;
  }
  const QString text = StringHandler::unparse(QString("\"").append(mTextString).append("\""));
  if (text.isEmpty() || Utilities::isMultiline(text)) {
    return false;
  }
  auto deviceRectOf = [&](const TextAnnotation *pTextAnnotation) {
    return painterTransform.mapRect(mapRectFromItem(pTextAnnotation, pTextAnnotation->boundingRect()));
  };
  const QRectF deviceRect = deviceRectOf(this);
  const qreal centerX = painterTransform.map(mapFromItem(pRootElement, pRootElement->boundingRect().center())).x();
  const qreal offset = deviceRect.center().x() - centerX;
  if (qAbs(offset) < deviceRect.width() / 2.0) {
    return false;
  }
  // the texts on the same side, the closest one is on top
  int position = 0;
  int count = 1;
  QRectF closestRect = deviceRect;
  foreach (ShapeAnnotation *pShapeAnnotation, pRootElement->getAllShapes()) {
    TextAnnotation *pTextAnnotation = dynamic_cast<TextAnnotation*>(pShapeAnnotation);
    if (!pTextAnnotation || pTextAnnotation == this || !pTextAnnotation->isShapeVisible() || pTextAnnotation->getTextString().isEmpty()) {
      continue;
    }
    const QRectF otherRect = deviceRectOf(pTextAnnotation);
    const qreal otherOffset = otherRect.center().x() - centerX;
    if (qAbs(otherOffset) < otherRect.width() / 2.0 || (otherOffset > 0) != (offset > 0)) {
      continue;
    }
    ++count;
    if (qAbs(otherOffset) < qAbs(offset)) {
      ++position;
      if (qAbs(otherOffset) < qAbs(closestRect.center().x() - centerX)) {
        closestRect = otherRect;
      }
    }
  }
  QFont font = painter->font();
  font.setFamily(mFontName);
  font.setWeight(mTextStyles.getWeight());
  font.setItalic(mTextStyles.isItalic());
  font.setUnderline(mTextStyles.isUnderLine());
  if (mFontSize > 0) {
    font.setPointSizeF(mFontSize);
  } else {
    const QRect textRect = QFontMetrics(font).boundingRect(text);
    const qreal factor = qMin(deviceRect.height() / qMax(1, textRect.width()), deviceRect.width() / qMax(1, textRect.height()));
    if (isTooSmall(font.pointSizeF() * deviceRect.width() / qMax(1, textRect.height()))) {
      return true;
    }
    if (isTooSmall(font.pointSizeF() * factor)) return true;
    font.setPointSizeF(font.pointSizeF() * factor);
  }
  const QFontMetricsF fontMetrics(font);
  const QString textToDraw = fontMetrics.elidedText(text, Qt::ElideRight, qMax(deviceRect.height(), 20.0 * fontMetrics.averageCharWidth()));
  const qreal lineHeight = fontMetrics.height();
  const qreal width = fontMetrics.horizontalAdvance(textToDraw) + 2.0;
  const qreal top = deviceRect.center().y() + (position - count / 2.0) * lineHeight;
  const qreal left = offset > 0 ? closestRect.left() : closestRect.right() - width;
  QRectF textRect(left, top, width, lineHeight);
  // don't write over a port on this side
  foreach (Element *pPort, pRootElement->getVisiblePorts()) {
    const QRectF portRect = painterTransform.mapRect(mapRectFromItem(pPort, pPort->boundingRect()));
    if (portRect.intersects(textRect)) {
      textRect.moveTop(portRect.top() - (count - position) * lineHeight);
    }
  }
  painter->save();
  painter->setFont(font);
  painter->setWorldTransform(QTransform());
  painter->drawText(textRect, Qt::AlignVCenter | (offset > 0 ? Qt::AlignLeft : Qt::AlignRight) | Qt::TextDontClip,
                    textToDraw);
  painter->restore();
  return true;
}

/*!
 * \brief TextAnnotation::drawAnnotation
 * Draws the text.
 * \param painter
 */
void TextAnnotation::drawAnnotation(QPainter *painter)
{
  QPointF p1 = mExtent.size() > 0 ? mExtent.at(0) : QPointF(-100.0, -100.0);
  QPointF p2 = mExtent.size() > 1 ? mExtent.at(1) : QPointF(100.0, 100.0);
  bool startInv = p1.x() > p2.x();
  applyLinePattern(painter);
  /* Don't apply the fill patterns on Text shapes. */
  /*applyFillPattern(painter);*/
  // store the existing transformations
  const QTransform painterTransform = painter->transform();
  if (drawHorizontally(painter, painterTransform)) {
    return;
  }
  const bool blockLabel = mpElement && isStyled();
  const qreal m11 = painterTransform.m11();
  const qreal m22 = painterTransform.m22();
  const qreal m12 = painterTransform.m12();
  const qreal m21 = painterTransform.m21();
  qreal xScale = qSqrt(m11*m11 + m12*m12);
  qreal yScale = qSqrt(m22*m22 + m21*m21);
  // set new transformation for the text based on rotation or scale.
  qreal invx = (m11 >= 0) ? 1.0 : -1.0;
  qreal invy = (m22 >= 0) ? 1.0 : -1.0;
  if ((m11 == 0) && (m22 == 0))
  {
    invx = (m12 > 0) ? -1.0 : 1.0;
    invy = (m21 > 0) ? 1.0 : -1.0;

    if ((!startInv && (m12 > 0)) || (startInv && (m12 < 0)))
    {
      invx = -1.0 * invx;
      invy = -1.0 * invy;
    }
  }
  QTransform curTransform = QTransform(qAbs(painterTransform.m11()), invx * painterTransform.m12(), painterTransform.m13(),
                                  invy * painterTransform.m21(), qAbs(painterTransform.m22()), painterTransform.m23(),
                                  painterTransform.m31(), painterTransform.m32(), painterTransform.m33())
                            .scale(1/xScale, 1/yScale);
  painter->setTransform(curTransform);
  // map the existing bounding rect to new transformation
  QRectF boundingRectangle = boundingRect();
  qreal xtl = (invx >= 0) ? boundingRectangle.left() : -boundingRectangle.right();
  qreal ytl = (invy >= 0) ? boundingRectangle.top() : -boundingRectangle.bottom();
  QRectF mappedBoundingRect = QRectF(xtl * xScale, ytl * yScale, boundingRectangle.width() * xScale, boundingRectangle.height() * yScale);
  // normalize the text for drawing
  QString textString = StringHandler::removeFirstLastQuotes(mTextString);
  textString = StringHandler::unparse(QString("\"").append(mTextString).append("\""));
  // Don't create new QFont instead get a font from painter and set the values on it and set it back.
  QFont font = painter->font();
  font.setFamily(mFontName);
  if (mFontSize > 0) {
    font.setPointSizeF(mFontSize);
  }
  font.setWeight(mTextStyles.getWeight());
  font.setItalic(mTextStyles.isItalic());
  // set font underline
  font.setUnderline(mTextStyles.isUnderLine());
  painter->setFont(font);
  /* From Modelica specification version 3.5-dev
   * "The style attribute fontSize specifies the font size. If the fontSize attribute is 0 the text is scaled to fit its extent. Otherwise, the size specifies the absolute size."
   */
  // if absolute font size is defined and is greater than 0 then we don't need to calculate the font size.
  if (mFontSize <= 0) {
    QFontMetrics fontMetrics(painter->font());
    QRect fontBoundRect = fontMetrics.boundingRect(mappedBoundingRect.toRect(), Qt::TextDontClip, textString);
    const qreal xFactor = mappedBoundingRect.width() / fontBoundRect.width();
    const qreal yFactor = mappedBoundingRect.height() / fontBoundRect.height();
    /* Ticket:4256
     * Text aspect when x1=x2 i.e, width is 0.
     * Use height.
     */
    const qreal factor = (mappedBoundingRect.width() != 0 && xFactor < yFactor) ? xFactor : yFactor;
    qreal fontSizeFactor = font.pointSizeF() * factor;
    if (blockLabel && isTooSmall(font.pointSizeF() * yFactor)) {
      return;
    }
    if (isTooSmall(fontSizeFactor)) return;
    font.setPointSizeF(fontSizeFactor);
    painter->setFont(font);
  }
  /* Try to get the elided text if calculated ((font size <= Helper::minimumTextFontSize OR if font size is absolute) AND text is not multiline).
   * Issue #8383 and #12754
   */
  QString textToDraw = textString;
  if (mappedBoundingRect.width() > 1 && ((mFontSize <= 0 && painter->font().pointSizeF() <= Helper::minimumTextFontSize) || (mFontSize > 0)) && !Utilities::isMultiline(textString)) {
    QFontMetrics fontMetrics(painter->font());
    // a label that is a bit longer than its place is more useful than one that is cut off
    const qreal maximumWidth = blockLabel ? qMax(2.0 * mappedBoundingRect.width(), 12.0 * fontMetrics.averageCharWidth()) : mappedBoundingRect.width();
    textToDraw = fontMetrics.elidedText(textString, Qt::ElideRight, maximumWidth);
    // if we get "..." i.e., QChar(0x2026) as textToDraw then don't draw anything
    if (textToDraw.compare(QChar(0x2026)) == 0) {
      textToDraw = "";
    }
  }
  Qt::Alignment alignment = StringHandler::getTextAlignment(mHorizontalAlignment);
  if ((invx < 0) ^ startInv)
  {
    if (alignment == Qt::AlignLeft)
      alignment = Qt::AlignRight;
    else if (alignment == Qt::AlignRight)
      alignment = Qt::AlignLeft;
  }
  // draw the font
  if (mpElement || mappedBoundingRect.width() != 0 || mappedBoundingRect.height() != 0) {
    painter->drawText(mappedBoundingRect, alignment | Qt::AlignVCenter | Qt::TextDontClip, textToDraw);
  }
}

/*!
 * \brief TextAnnotation::getOMCShapeAnnotation
 * \return the shape annotation in format as returned by OMC.
 */
QString TextAnnotation::getOMCShapeAnnotation()
{
  QStringList annotationString;
  annotationString.append(GraphicItem::getOMCShapeAnnotation());
  annotationString.append(FilledShape::getOMCShapeAnnotation());
  // get the extents
  annotationString.append(mExtent.toQString());
  // get the text string
  annotationString.append(mOriginalTextString.toQString());
  // get the font size
  annotationString.append(mFontSize.toQString());
  // get the text color
  annotationString.append(mLineColor.toQString());
  // font name
  annotationString.append(mFontName.toQString());
  // text style
  annotationString.append(mTextStyles.toQString());
  // horizontal alignment
  annotationString.append(mHorizontalAlignment.toQString());
  return annotationString.join(",");
}

/*!
 * \brief TextAnnotation::getOMCShapeAnnotationWithShapeName
 * \return the shape annotation in format as returned by OMC wrapped in Text keyword.
 */
QString TextAnnotation::getOMCShapeAnnotationWithShapeName()
{
  return QString("Text(%1)").arg(getOMCShapeAnnotation());
}

/*!
 * \brief TextAnnotation::getShapeAnnotation
 * \return the shape annotation in Modelica syntax.
 */
QString TextAnnotation::getShapeAnnotation()
{
  QStringList annotationString;
  annotationString.append(GraphicItem::getShapeAnnotation());
  annotationString.append(FilledShape::getTextShapeAnnotation());
  // get the extents
  if (mExtent.isDynamicSelectExpression() || mExtent.size() > 1) {
    annotationString.append(QString("extent=%1").arg(mExtent.toQString()));
  }
  // get the text string
  annotationString.append(QString("textString=%1").arg(mOriginalTextString.toQString()));
  // get the font size
  if (mFontSize.isDynamicSelectExpression() || mFontSize.toQString().compare(QStringLiteral("0")) != 0) {
    annotationString.append(QString("fontSize=%1").arg(mFontSize.toQString()));
  }
  // get the font name
  /* Ticket:4204
   * Don't insert the default font name as it might be operating system specific.
   */
  if (mFontName.isDynamicSelectExpression() || (!mFontName.isEmpty() && StringHandler::removeFirstLastQuotes(mFontName.toQString()).compare(Helper::systemFontInfo.family()) != 0)) {
    annotationString.append(QString("fontName=%1").arg(mFontName.toQString()));
  }
  // get the font styles
  if (mTextStyles.size() > 0) {
    annotationString.append(QString("textStyle=%1").arg(mTextStyles.toQString()));
  }
  // get the font horizontal alignment
  if (mHorizontalAlignment.isDynamicSelectExpression() || mHorizontalAlignment.toQString().compare(QStringLiteral("TextAlignment.Center")) != 0) {
    annotationString.append(QString("horizontalAlignment=%1").arg(mHorizontalAlignment.toQString()));
  }
  return QString("Text(").append(annotationString.join(",")).append(")");
}

/*!
 * \brief TextAnnotation::getShapeAnnotationJSON
 * Returns Text annotation in JSON format.
 * \return
 */
QJsonObject TextAnnotation::getShapeAnnotationJSON()
{
  QJsonObject jsonObject;
  jsonObject.insert("extent", mExtent.serialize());
  jsonObject.insert("textString", mOriginalTextString.serialize());
  jsonObject.insert("fontSize", mFontSize.serialize());
  jsonObject.insert("textColor", mLineColor.serialize());
  jsonObject.insert("fontName", mFontName.serialize());
  jsonObject.insert("textStyle", mTextStyles.serialize());
  jsonObject.insert("horizontalAlignment", mHorizontalAlignment.serialize());
  return jsonObject;
}

void TextAnnotation::updateShape(ShapeAnnotation *pShapeAnnotation)
{
  // set the default values
  GraphicItem::setDefaults(pShapeAnnotation);
  FilledShape::setDefaults(pShapeAnnotation);
  ShapeAnnotation::setDefaults(pShapeAnnotation);
}

ModelInstance::Extend *TextAnnotation::getExtend() const
{
  return mpText->getParentExtend();
}

namespace {
using LabelLookup = std::function<double(const QString &)>;
constexpr double missingValue = std::numeric_limits<double>::quiet_NaN();

class LabelExpression
{
public:
  LabelExpression(const QString &text, const LabelLookup &lookup) : mText(text), mLookup(lookup) {}

  double evaluate()
  {
    const double value = expression(0, 0);
    return mPos == mText.size() ? value : missingValue;
  }

private:
  const QString &mText;
  const LabelLookup &mLookup;
  int mPos = 0;

  QChar peek()
  {
    while (mPos < mText.size() && mText.at(mPos).isSpace()) ++mPos;
    return mPos < mText.size() ? mText.at(mPos) : QChar();
  }

  double expression(int minPriority, int depth)
  {
    if (depth > 32) return missingValue;
    const auto first = peek();
    double value;
    if (first == '(') {
      ++mPos;
      value = expression(0, depth + 1);
      if (peek() != ')') return missingValue;
      ++mPos;
    } else if (first == '+' || first == '-') {
      ++mPos;
      value = expression(3, depth + 1);
      if (first == '-') value = -value;
    } else {
      static const QRegularExpression operand(
        R"(\G(?:(\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?|[A-Za-z_]\w*(?:\[\d+(?:,\d+)*\])?(?:\.[A-Za-z_]\w*(?:\[\d+(?:,\d+)*\])?)*))");
      const auto match = operand.match(mText, mPos);
      if (!match.hasMatch()) return missingValue;
      mPos = match.capturedEnd();
      if (match.capturedStart(1) >= 0) {
        bool ok;
        value = match.captured().toDouble(&ok);
        if (!ok) return missingValue;
      } else {
        value = mLookup(match.captured());
      }
    }

    while (std::isfinite(value)) {
      const auto op = peek();
      const int priority = (op == '+' || op == '-') ? 1 : (op == '*' || op == '/') ? 2 : op == '^' ? 3 : -1;
      if (priority < minPriority) return value;
      ++mPos;
      const double rhs = expression(op == '^' ? priority : priority + 1, depth + 1);
      if (!std::isfinite(rhs)) return missingValue;
      if (op == '+') value += rhs;
      else if (op == '-') value -= rhs;
      else if (op == '*') value *= rhs;
      else if (op == '/') {
        if (rhs == 0) return missingValue;
        value /= rhs;
      } else value = std::pow(value, rhs);
    }
    return missingValue;
  }
};

QString renderLabels(const QString &pattern, bool playback, const LabelLookup &lookup)
{
  // Match escaped percents first. Ordinary parameter macros keep the standard unit and enumeration handling.
  static const QRegularExpression results(R"(%%|%\[((?:[^\[\]\r\n]|\[\d+(?:,\d+)*\])+)\](:\.\d{1,2}[fFeEgG])?)");
  static const QRegularExpression parameters(R"(%%|%\{([^{}\r\n]+)\}(:\.\d{1,2}[fFeEgG])?|%([A-Za-z_]\w*(?:\.\w+)*:\.\d{1,2}[fFeEgG]))");
  static const QRegularExpression format(R"(:\.(\d{1,2})([fFeEgG])$)");
  static const QRegularExpression plainParameter(R"(^\w+(?:\.\w+)*$)");
  auto matches = (playback ? results : parameters).globalMatch(pattern);
  QString label;
  int offset = 0;
  while (matches.hasNext()) {
    const auto match = matches.next();
    if (match.captured() == "%%") continue;
    QString input = match.captured(1) + match.captured(2);
    if (input.isEmpty()) input = match.captured(3);
    if (!playback && plainParameter.match(input).hasMatch()) continue;

    const auto spec = format.match(input);
    const int precision = spec.hasMatch() ? spec.captured(1).toInt() : 6;
    const char style = spec.hasMatch() ? spec.captured(2).at(0).toLatin1() : 'g';
    if (spec.hasMatch()) input.truncate(spec.capturedStart());
    const double value = LabelExpression(input, lookup).evaluate();
    label += pattern.mid(offset, match.capturedStart() - offset);
    if (std::isfinite(value) && precision <= 16) {
      label += QString::number(value, style, precision);
    } else {
      label += QStringLiteral("[%1]").arg(input);
    }
    offset = match.capturedEnd();
  }
  return offset ? label + pattern.mid(offset) : pattern;
}
}

QString TextAnnotation::labelHelp()
{
  return tr("Parameters  %gain, %gain:.2f, %{length*1000:.1f} mm\n"
            "Playback  %[p], %[p/100000:.2f] bar, %[time:.1f] s\n"
            "Use +, -, *, /, ^ and parentheses. Formats and calculations use raw values.");
}

double TextAnnotation::labelParameter(const QString &name) const
{
  auto root = mpElement ? mpElement->getRootParentElement() : nullptr;
  auto widget = mpGraphicsView ? mpGraphicsView->getModelWidget() : nullptr;
  auto model = root ? root->getModel() : widget ? widget->getModelInstance() : nullptr;
  if (!model) return missingValue;
  const auto parameter = root ? root->getParameterDisplayString(name) : widget->getParameterDisplayString(name);
  bool ok;
  const double value = parameter.first.toDouble(&ok);
  if (ok) return value;
  const auto evaluated = model->getVariableValueOrBinding(name, true);
  return evaluated && evaluated->isNumber() ? evaluated->realValue() : missingValue;
}

bool TextAnnotation::updateResultLabel(double time)
{
  if (mOriginalTextString.isDynamicSelectExpression() || !mOriginalTextString.contains("%[")) return false;
  QString prefix;
  for (auto element = mpElement; element; element = element->getParentElement()) {
    if (!element->isExtend()) prefix.prepend(element->getName() + ".");
  }
  auto variables = MainWindow::instance()->getVariablesWidget();
  const auto label = renderLabels(mOriginalTextString, true, [&](const QString &name) {
    if (name == "time") return time;
    const auto value = variables->readVariableValue(prefix + name, time, false);
    return value.second ? value.first : labelParameter(name);
  });
  updateTextString(label);
  return true;
}

void TextAnnotation::initUpdateTextString()
{
  if (mOriginalTextString.contains("%")) {
    updateTextString();
  }
}

/*!
 * \brief TextAnnotation::updateTextStringHelper
 * Helper function for TextAnnotation::updateTextString()
 * \param regExp
 */
void TextAnnotation::updateTextStringHelper(QRegularExpression regExp)
{
  int pos = 0;
  QRegularExpressionMatch match = regExp.match(mTextString, pos);
  while (match.hasMatch()) {
    pos = match.capturedStart();
    QString variable = match.captured(0).trimmed();
    if ((!variable.isEmpty()) && (variable.compare("%%") != 0) && (variable.compare("%name") != 0) && (variable.compare("%class") != 0)) {
      variable.remove("%");
      variable = StringHandler::removeFirstLastCurlBrackets(variable);
      if (!variable.isEmpty()) {
        /* Ticket:4204
         * If we have extend element then call Element::getParameterDisplayString from root element.
         */
        QPair<QString, bool> parameterValue;
        if (mpElement) {
          parameterValue = mpElement->getRootParentElement()->getParameterDisplayString(variable);
        } else if (mpGraphicsView && mpGraphicsView->getModelWidget()) {
          parameterValue = mpGraphicsView->getModelWidget()->getParameterDisplayString(variable);
        }
        if (parameterValue.second || !parameterValue.first.isEmpty()) {
          QString textValue = parameterValue.first;
          QPair<QString, bool> unit;
          QPair<QString, bool> displayUnit;
          // Look for unit and displayUnit in the variable element.
          ModelInstance::Element *pElement = nullptr;
          if (mpElement) {
            unit = mpElement->getRootParentElement()->getParameterModifierValue(variable, "unit");
            displayUnit = mpElement->getRootParentElement()->getParameterModifierValue(variable, "displayUnit");
            pElement = mpElement->getRootParentElement()->getModel()->lookupElement(variable);
          } else if (mpGraphicsView && mpGraphicsView->getModelWidget() && mpGraphicsView->getModelWidget()->getModelInstance()) {
            unit = mpGraphicsView->getModelWidget()->getParameterModifierValue(variable, "unit");
            displayUnit = mpGraphicsView->getModelWidget()->getParameterModifierValue(variable, "displayUnit");
            pElement = mpGraphicsView->getModelWidget()->getModelInstance()->lookupElement(variable);
          }

          if (pElement) {
            if (!displayUnit.second) {
              displayUnit = pElement->getModifierValueFromType(QStringList() << "displayUnit");
            }
            if (!unit.second) {
              unit = pElement->getModifierValueFromType(QStringList() << "unit");
            }
          }
          // if display unit is still empty then use unit
          if (displayUnit.first.isEmpty()) {
            displayUnit = unit;
          }
          QString textValueWithDisplayUnit;
          // Do not show displayUnit if value is not a literal constant or if displayUnit is empty or if unit and displayUnit are 1!
          if (!Utilities::isValueLiteralConstant(textValue) || displayUnit.first.isEmpty() || (displayUnit.first.compare("1") == 0 && unit.first.compare("1") == 0)) {
            textValueWithDisplayUnit = textValue;
          } else if (unit.first.compare(displayUnit.first) == 0) {  // Do not do any conversion if unit and displayUnit are same.
            textValueWithDisplayUnit = QString("%1 %2").arg(textValue, OMPlot::Plot::convertUnitToSymbol(displayUnit.first));
          } else {
            OMCProxy *pOMCProxy = MainWindow::instance()->getOMCProxy();
            OMCInterface::convertUnits_res convertUnit = pOMCProxy->convertUnits(unit.first, displayUnit.first);
            if (convertUnit.unitsCompatible) {
              qreal convertedValue = Utilities::convertUnit(textValue.toDouble(), convertUnit.offset, convertUnit.scaleFactor);
              textValue = StringHandler::number(convertedValue);
              textValueWithDisplayUnit = QString("%1 %2").arg(textValue, OMPlot::Plot::convertUnitToSymbol(displayUnit.first));
            } else {
              textValueWithDisplayUnit = QString("%1 %2").arg(textValue, OMPlot::Plot::convertUnitToSymbol(unit.first));
            }
          }
          mTextString.replace(pos, match.capturedLength(0), textValueWithDisplayUnit);
          pos += textValueWithDisplayUnit.length();
        } else { /* if the value of %\\W* is empty then remove the % sign. */
          mTextString.replace(pos, 1, "");
        }
      } else { /* if there is just alone % then remove it. Because if you want to print % then use %%. */
        mTextString.replace(pos, 1, "");
      }
    } else {
      pos += match.capturedLength(0);
    }
    match = regExp.match(mTextString, pos);
  }
}

/*!
 * \brief TextAnnotation::updateTextString
 * Updates the text to display.
 * \param textString
 */
void TextAnnotation::updateTextString(const QString &textString)
{
  /* From Modelica Spec 32revision2,
   * There are a number of common macros that can be used in the text, and they should be replaced when displaying
   * the text as follows:
   * - %par replaced by the value of the parameter par. The intent is that the text is easily readable, thus if par is
   * of an enumeration type, replace %par by the item name, not by the full name.
   * [Example: if par="Modelica.Blocks.Types.Enumeration.Periodic", then %par should be displayed as "Periodic"]
   * - %% replaced by %
   * - %name replaced by the name of the element (i.e. the identifier for it in in the enclosing class).
   * - %class replaced by the name of the class.
   */
  /* if textString is empty then use the original text string.
   * otherwise use the one passed by the user. This is used during DynamicSelect.
   */
  if (textString.isEmpty()) {
    mTextString = mOriginalTextString;
  } else {
    mTextString = textString;
  }

  LineAnnotation *pLineAnnotation = dynamic_cast<LineAnnotation*>(parentItem());
  if (pLineAnnotation) {
    if (mTextString.toLower().contains("%condition")) {
      if (!pLineAnnotation->getCondition().isEmpty()) {
        mTextString.replace(QRegularExpression("%condition"), pLineAnnotation->getCondition());
      }
      if (pLineAnnotation->getPriority() > 1) {
        mTextString.prepend(QString("%1: ").arg(pLineAnnotation->getPriority()));
      }
    }
  } else {
    if (!mTextString.contains("%")) {
      return;
    }

    if (mTextString.contains("%{") || mTextString.contains(":.")) {
      mTextString = renderLabels(mTextString, false, [this](const QString &name) { return labelParameter(name); });
    }
    static const QRegularExpression resultToken(R"((?<!%)%(?=\[))");
    mTextString.replace(resultToken, "%%");
    // %name is only for text annotations inside the element.
    if (mpElement) {
      if (mTextString.toLower().contains("%name")) {
        QString name = mpElement->getName();
        if (mpElement->getModelComponent() && mpElement->getModelComponent()->getDimensions().isArray()) {
          name.append("[" % mpElement->getModelComponent()->getDimensions().getTypedDimensionsString() % "]");
        }
        mTextString.replace(QRegularExpression("%name"), name);
      }
      if (mTextString.toLower().contains("%class")) {
        mTextString.replace(QRegularExpression("%class"), mpElement->getClassName());
      }
    } else {
      if (mTextString.toLower().contains("%class")) {
        mTextString.replace(QRegularExpression("%class"), mpGraphicsView->getModelWidget()->getLibraryTreeItem()->getName());
      }
    }

    if (!mTextString.contains("%")) {
      return;
    }
    /* handle variables now */
    updateTextStringHelper(QRegularExpression("(%%|%\\{?\\w+(\\.\\w+)*\\}?)"));
    /* call again with non-word characters so invalid % can be removed. */
    updateTextStringHelper(QRegularExpression("(%%|%\\{?\\W+(\\.\\W+)*\\}?)"));
    /* handle %% */
    if (mTextString.toLower().contains("%%")) {
      mTextString.replace(QRegularExpression("%%"), "%");
    }
  }
}
