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

#include "CornerItem.h"
#include "Element.h"
#include "Modeling/Commands.h"
#include "Util/Style.h"

#include <QApplication>

/*!
 * \brief drawHandle
 * Draws a square handle. The size is constant since the handles ignore the transformations of the view.
 * \param painter
 * \param rectangle - the bounding rectangle of the handle
 * \param color
 */
static void drawHandle(QPainter *painter, const QRectF &rectangle, const QColor &color)
{
  painter->save();
  painter->setRenderHint(QPainter::Antialiasing, false);
  painter->setPen(QPen(color, 1));
  painter->setBrush(Style::surfaceColor());
  painter->drawRect(rectangle.adjusted(1, 1, -1, -1));
  painter->restore();
}

/*!
  \class CornerItem
  \brief Corner items for each point of LineAnnotation and PolygonAnnotation type shapes.
  */
/*!
  \param x - the x-axis position of the point.
  \param y - the y-axis position of the point.
  \param connectedPointIndex - the index value of the point.
  \param pParent - pointer to ShapeAnnotation
  */
CornerItem::CornerItem(qreal x, qreal y, int connectedPointIndex, ShapeAnnotation *pParent)
  : QGraphicsItem(pParent)
{
  mpShapeAnnotation = pParent;
  initialize(x, y, connectedPointIndex);
  mIsSystemLibrary = mpShapeAnnotation->getGraphicsView()->getModelWidget()->getLibraryTreeItem()->isSystemLibrary();
  mIsElementMode = mpShapeAnnotation->getGraphicsView()->getModelWidget()->isElementMode();
  mIsInherited = mpShapeAnnotation->isInheritedShape();
  mIsOMSConnector = (mpShapeAnnotation->getGraphicsView()->getModelWidget()->getLibraryTreeItem()->isSSP() &&
                   mpShapeAnnotation->getGraphicsView()->getModelWidget()->getLibraryTreeItem()->getOMSModelConnector());
  mIsVisualizationView = mpShapeAnnotation->getGraphicsView()->isVisualizationView();
  /* Shapes manipulation via CornerItem's if the class is not a system library class
   * AND not inherited shape
   * AND not a OMS connector i.e., input/output signals of fmu
   */
  if (!mIsSystemLibrary && !mIsElementMode && !mIsInherited && !mIsOMSConnector) {
    connect(this, &CornerItem::cornerItemMoved, mpShapeAnnotation, &ShapeAnnotation::updateCornerItemPoint);
    connect(this, &CornerItem::cornerItemPress, mpShapeAnnotation, &ShapeAnnotation::cornerItemPressed);
    connect(this, &CornerItem::cornerItemRelease, mpShapeAnnotation, &ShapeAnnotation::cornerItemReleased);
  }
}

void CornerItem::initialize(qreal x, qreal y, int connectedPointIndex)
{
  mOldScenePosition = QPointF();
  setConnectedPointIndex(connectedPointIndex);
  setCursor(Qt::ArrowCursor);
  setToolTip(Helper::clickAndDragToResize + QString::number(mConnectedPointIndex));
  setPos(x, y);
  setFlags(QGraphicsItem::ItemIgnoresTransformations | QGraphicsItem::ItemIsSelectable);
  mRectangle = QRectF (-4, -4, 8, 8);
  mIsSystemLibrary = false;
  mIsElementMode = false;
  mIsInherited = false;
  mIsOMSConnector = false;
  mIsVisualizationView = false;
}

/*!
  Returns the bounding rectangle of the CornerItem.
  \return the bounding rectangle.
  */
QRectF CornerItem::boundingRect() const
{
  return mRectangle;
}

/*!
  Reimplementation of paint.\n
  Draws the rectangle shape for the CornerItem.
  \param painter - pointer to QPainter
  \param option - pointer to QStyleOptionGraphicsItem
  \param widget - pointer to QWidget
  */
void CornerItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
  Q_UNUSED(option);
  Q_UNUSED(widget);

  // the handles are only shown on the screen
  if (mpShapeAnnotation && !mpShapeAnnotation->getGraphicsView()->isPaintingViewport()) {
    return;
  }
  const bool isReadOnly = mIsSystemLibrary || mIsElementMode || mIsInherited || mIsOMSConnector;
  drawHandle(painter, mRectangle, isReadOnly ? Style::textMutedColor() : Style::accentColor());
}

/*!
 * Reimplementation of mousePressEvent.\n
 * Emits the CornerItem::CornerItemPress SIGNAL. Stores the old position of the CornerItem.
 * \brief CornerItem::mousePressEvent
 * \param event - pointer to QGraphicsSceneMouseEvent
 */
void CornerItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
  if (event->button() == Qt::LeftButton && !mIsVisualizationView) {
    if (!signalsBlocked()) {
      emit cornerItemPress(mConnectedPointIndex);
    }
    mOldScenePosition = scenePos();
  }
  QGraphicsItem::mousePressEvent(event);
}

/*!
 * \brief CornerItem::mouseMoveEvent
 * \param event
 * Reimplementation of mouseMoveEvent.\n
 * If CornerItem position has changed then emits the CornerItem::CornerItemMoved SIGNAL.
 */
void CornerItem::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
  if (mIsInherited || mIsVisualizationView || mIsOMSConnector) {
    QGraphicsItem::mouseMoveEvent(event);
    return;
  }
  /* if line is a connection or transition then make the first and last point non movable.
   * if line is initial state then make the first point non movable.
   */
  if (mpShapeAnnotation) {
    LineAnnotation *pLineAnnotation = dynamic_cast<LineAnnotation*>(mpShapeAnnotation);
    if (pLineAnnotation) {
      QVector<QPointF> points = pLineAnnotation->getPoints();
      if ((((pLineAnnotation->isConnection() || pLineAnnotation->isTransition()) && (mConnectedPointIndex == 0 || mConnectedPointIndex == points.size() - 1))
           || (pLineAnnotation->isInitialState() && mConnectedPointIndex == 0))) {
        QGraphicsItem::mouseMoveEvent(event);
        return;
      }
    }
  }
  // indicates that user is dragging the resizer item
  if (mpShapeAnnotation->isCornerItemClicked()) {
    if (!signalsBlocked()) {
      QPointF positionDifference = mpShapeAnnotation->getGraphicsView()->movePointByGrid(event->scenePos() - scenePos());
      if (scenePos() != scenePos() + positionDifference) {
        emit cornerItemMoved(mConnectedPointIndex, scenePos() + positionDifference);
      }
    }
  }
  QGraphicsItem::mouseMoveEvent(event);
}

/*!
 * Reimplementation of mouseReleaseEvent.\n
 * Emits the CornerItem::CornerItemRelease SIGNAL.\n
 * Checks the CornerItem old position with the current position.
 * \brief CornerItem::mouseReleaseEvent
 * \param event - pointer to QGraphicsSceneMouseEvent
 */
void CornerItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
  QGraphicsItem::mouseReleaseEvent(event);
  if (event->button() == Qt::LeftButton && !mIsVisualizationView) {
    if (!signalsBlocked()) {
      emit cornerItemRelease(mOldScenePosition != scenePos());
    }
  }
}

/*!
  \class ResizerItem
  \brief Represents a square resize handle at a corner of the Component.
  */
/*!
  \param pComponent - pointer to Component.
  */
ResizerItem::ResizerItem(Element *pComponent)
  : mIsPressed(false)
{
  setZValue(4000);
  setFlags(QGraphicsItem::ItemIgnoresTransformations | QGraphicsItem::ItemIsSelectable);
  setCursor(Qt::ArrowCursor);
  setToolTip(Helper::clickAndDragToResize);
  mpComponent = pComponent;
  mActivePen = QPen(Style::accentColor());
  mActivePen.setCosmetic(true);
  mInheritedActivePen = QPen(Style::textMutedColor());
  mInheritedActivePen.setCosmetic(true);
  mPassivePen = QPen(Qt::transparent);
  mPassivePen.setCosmetic(true);
  mRectangle = QRectF (-4, -4, 8, 8);
  mPen = mPassivePen;
}

/*!
  Sets the ResizerItem position i.e top, left, right or bottom.
  \param position - ResizePositions
  */
void ResizerItem::setResizePosition(ResizePositions position)
{
  mResizeposition = position;
}

/*!
  Returns the CornerItem position i.e top, left, right or bottom.
  \return the ResizerItem position.
  */
ResizerItem::ResizePositions ResizerItem::getResizePosition()
{
  return mResizeposition;
}

/*!
  Sets the active pen for drawing.
  \see setPassive();
  */
void ResizerItem::setActive()
{
  setZValue(4000);
  if (mpComponent->isInheritedElement()
      || (mpComponent->getLibraryTreeItem() && mpComponent->getLibraryTreeItem()->isSSP()
          && mpComponent->getLibraryTreeItem()->getOMSModelConnector())) {
    mPen = mInheritedActivePen;
  } else {
    mPen = mActivePen;
  }
  // the signals are blocked when the element can't be resized. The view is flipped vertically.
  if (signalsBlocked()) {
    setCursor(Qt::ArrowCursor);
  } else if (mResizeposition == ResizerItem::BottomLeft || mResizeposition == ResizerItem::TopRight) {
    setCursor(Qt::SizeBDiagCursor);
  } else {
    setCursor(Qt::SizeFDiagCursor);
  }
  setToolTip(Helper::clickAndDragToResize);
  setVisible(true);
}

/*!
  Sets the passive pen for drawing.
  \see setPassive();
  */
void ResizerItem::setPassive()
{
  setZValue(-4000);
  mPen = mPassivePen;
  setToolTip("");
  setVisible(false);
}

/*!
  Returns the bounding rectangle of the CornerItem.
  \return the bounding rectangle.
  */
QRectF ResizerItem::boundingRect() const
{
  return mRectangle;
}

/*!
  Reimplementation of paint.\n
  Draws the rectangle shape for the ResizerItem.
  \param painter - pointer to QPainter
  \param option - pointer to QStyleOptionGraphicsItem
  \param widget - pointer to QWidget
  */
void ResizerItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
  Q_UNUSED(option);
  Q_UNUSED(widget);
  // the handles are only shown on the screen
  if (!mpComponent->getGraphicsView()->isPaintingViewport() || mPen.color().alpha() == 0) {
    return;
  }
  drawHandle(painter, mRectangle, mPen.color());
}

/*!
  Returns true if the mouse is pressed on ResizerItem.
  \return true/false
  */
bool ResizerItem::isPressed()
{
  return mIsPressed;
}

/*!
  Reimplementation of mousePressEvent.\n
  Emits the ResizerItem::resizerItemPressed SIGNAL. Stores the old position of the ResizerItem.
  \param event - pointer to QGraphicsSceneMouseEvent
  */
void ResizerItem::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
  if (event->button() == Qt::LeftButton && !mpComponent->getGraphicsView()->isVisualizationView()) {
    emit resizerItemPressed(this);
    mIsPressed = true;
    mPressScreenPosition = event->screenPos();
    mIsDragged = false;
  }
  QGraphicsItem::mousePressEvent(event);
}

/*!
  Reimplementation of mouseMoveEvent.\n
  Emits the ResizerItem::resizerItemMoved SIGNAL if mouse is pressed on ResizerItem.
  \param event - pointer to QGraphicsSceneMouseEvent
  */
void ResizerItem::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
  // indicates that user is dragging the resizer item
  if (mIsPressed) {
    // a small twitch of the mouse during a click must not resize the item
    if (!mIsDragged && (event->screenPos() - mPressScreenPosition).manhattanLength() < QApplication::startDragDistance() / 2) {
      return;
    }
    mIsDragged = true;
    QPointF positionDifference = mpComponent->getGraphicsView()->movePointByGrid(event->scenePos() - scenePos());
    emit resizerItemMoved(scenePos() + positionDifference);
  }
  QGraphicsItem::mouseMoveEvent(event);
}

/*!
  Reimplementation of mouseReleaseEvent.\n
  Emits the ResizerItem::resizerItemMoved SIGNAL if mouse is pressed on ResizerItem.
  \param event - pointer to QGraphicsSceneMouseEvent
  */
void ResizerItem::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
  QGraphicsItem::mouseReleaseEvent(event);
  if (event->button() == Qt::LeftButton && !mpComponent->getGraphicsView()->isVisualizationView()) {
    mIsPressed = false;
    emit resizerItemReleased();
    if (mIsDragged) {
      emit resizerItemPositionChanged();
    }
  }
}

/*!
  \class OriginItem
  \brief Represents a cross at the origin of the Component.
  */
/*!
  \param pComponent - pointer to Component.
  */
OriginItem::OriginItem(Element *pComponent)
{
  mpComponent = pComponent;
  mpShapeAnnotation = 0;
  initialize();
}

/*!
 * \brief OriginItem::OriginItem
 * \param pShapeAnnotation
 */
OriginItem::OriginItem(ShapeAnnotation *pShapeAnnotation)
{
  mpComponent = 0;
  mpShapeAnnotation = pShapeAnnotation;
  initialize();
}

/*!
 * \brief OriginItem::initialize
 */
void OriginItem::initialize()
{
  setZValue(4000);
  mActivePen = QPen(Style::accentColor(), 2);
  mActivePen.setCosmetic(true);
  mInheritedActivePen = QPen(Style::textMutedColor(), 2);
  mInheritedActivePen.setCosmetic(true);
  mPassivePen = QPen(Qt::transparent, 2);
  mPassivePen.setCosmetic(true);
  mRectangle = QRectF (-1, -1, 2, 2);
  mPen = mPassivePen;
}

/*!
 * \brief OriginItem::setActive
 * Sets the pen to active color.
 * Sets the zValue of item to 3000 so that it shows on top of everything.
 */
void OriginItem::setActive()
{
  setZValue(4000);
  if ((mpShapeAnnotation && mpShapeAnnotation->isInheritedShape())
      || (mpComponent && (mpComponent->isInheritedElement()
                          || (mpComponent->getLibraryTreeItem() && mpComponent->getLibraryTreeItem()->isSSP()
                              && mpComponent->getLibraryTreeItem()->getOMSModelConnector())))) {
    mPen = mInheritedActivePen;
  } else {
    mPen = mActivePen;
  }
}

/*!
 * \brief OriginItem::setPassive
 * Sets the pen to passive color.
 * Sets the zValue of item to -3000 so that it shows on bottom of everything.
 */
void OriginItem::setPassive()
{
  setZValue(-4000);
  mPen = mPassivePen;
}

/*!
  Reimplementation of paint.\n
  Draws the cross shape for the OriginItem.
  \param painter - pointer to QPainter
  \param option - pointer to QStyleOptionGraphicsItem
  \param widget - pointer to QWidget
  */
void OriginItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
  Q_UNUSED(option);
  Q_UNUSED(widget);
  // the origin is only shown on the screen
  if ((mpShapeAnnotation && mpShapeAnnotation->getGraphicsView() && !mpShapeAnnotation->getGraphicsView()->isPaintingViewport())
      || (mpComponent && mpComponent->getGraphicsView() && !mpComponent->getGraphicsView()->isPaintingViewport())) {
    return;
  }
  painter->setRenderHint(QPainter::Antialiasing);
  painter->setPen(mPen);
  // draw horizontal Line
  painter->drawLine(-1, 0, 1, 0);
  // draw vertical Line
  painter->drawLine(0, -1, 0, 1);
}
