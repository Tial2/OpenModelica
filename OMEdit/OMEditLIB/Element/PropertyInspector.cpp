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

#include "PropertyInspector.h"
#include "ElementProperties.h"
#include "MainWindow.h"
#include "Modeling/LibraryTreeWidget.h"
#include "Modeling/ModelWidgetContainer.h"
#include "Util/Helper.h"
#include "Util/StringHandler.h"
#include "Util/Utilities.h"

#include <QApplication>
#include <QGraphicsScene>
#include <QHBoxLayout>
#include <QPixmap>
#include <QPushButton>
#include <QStringBuilder>
#include <QVBoxLayout>

static const int RefreshDelay = 120;
static const int HeaderIconSize = 32;

/*!
 * \brief PropertyInspector::PropertyInspector
 * \param pParent
 */
PropertyInspector::PropertyInspector(QWidget *pParent)
  : QWidget(pParent)
{
  setMinimumWidth(240);
  // Building the form calls the compiler so wait until the selection settles.
  mRefreshTimer.setSingleShot(true);
  mRefreshTimer.setInterval(RefreshDelay);
  connect(&mRefreshTimer, &QTimer::timeout, this, &PropertyInspector::refresh);
  // header
  mpIconLabel = new Label;
  mpIconLabel->setFixedSize(HeaderIconSize, HeaderIconSize);
  mpIconLabel->setAlignment(Qt::AlignCenter);
  mpTitleLabel = new Label;
  mpTitleLabel->setProperty("role", "title");
  mpTitleLabel->setElideMode(Qt::ElideMiddle);
  mpCaptionLabel = new Label;
  mpCaptionLabel->setProperty("role", "caption");
  mpCaptionLabel->setElideMode(Qt::ElideMiddle);
  QVBoxLayout *pTitleLayout = new QVBoxLayout;
  pTitleLayout->setSpacing(4);
  pTitleLayout->addWidget(mpTitleLabel);
  pTitleLayout->addWidget(mpCaptionLabel);
  QHBoxLayout *pIconTitleLayout = new QHBoxLayout;
  pIconTitleLayout->setSpacing(8);
  pIconTitleLayout->addWidget(mpIconLabel, 0, Qt::AlignTop);
  pIconTitleLayout->addLayout(pTitleLayout, 1);
  mpDescriptionLabel = new Label;
  mpDescriptionLabel->setTextFormat(Qt::PlainText);
  mpDescriptionLabel->setWordWrap(true);
  mpHintLabel = new Label;
  mpHintLabel->setProperty("role", "caption");
  mpHintLabel->setTextFormat(Qt::PlainText);
  mpHintLabel->setWordWrap(true);
  QVBoxLayout *pHeaderLayout = new QVBoxLayout;
  pHeaderLayout->setContentsMargins(12, 12, 12, 8);
  pHeaderLayout->setSpacing(8);
  pHeaderLayout->addLayout(pIconTitleLayout);
  pHeaderLayout->addWidget(mpDescriptionLabel);
  pHeaderLayout->addWidget(mpHintLabel);
  // parameters
  mpFormLayout = new QVBoxLayout;
  mpFormLayout->setContentsMargins(0, 0, 0, 0);
  // bottom bar
  mpStatusLabel = new Label;
  mpStatusLabel->setProperty("role", "caption");
  mpResetButton = new QPushButton(Helper::reset);
  mpResetButton->setAutoDefault(false);
  connect(mpResetButton, &QPushButton::clicked, this, &PropertyInspector::reset);
  mpApplyButton = new QPushButton(Helper::apply);
  mpApplyButton->setProperty("kind", "primary");
  mpApplyButton->setAutoDefault(false);
  connect(mpApplyButton, &QPushButton::clicked, this, &PropertyInspector::apply);
  mpButtonBar = new QWidget;
  QHBoxLayout *pButtonBarLayout = new QHBoxLayout;
  pButtonBarLayout->setContentsMargins(12, 8, 12, 8);
  pButtonBarLayout->setSpacing(8);
  pButtonBarLayout->addWidget(mpStatusLabel, 1);
  pButtonBarLayout->addWidget(mpResetButton);
  pButtonBarLayout->addWidget(mpApplyButton);
  mpButtonBar->setLayout(pButtonBarLayout);
  mpButtonBar->hide();
  // main layout
  QVBoxLayout *pMainLayout = new QVBoxLayout;
  pMainLayout->setContentsMargins(0, 0, 0, 0);
  pMainLayout->setSpacing(0);
  pMainLayout->addLayout(pHeaderLayout);
  pMainLayout->addLayout(mpFormLayout, 1);
  // keeps the header at the top when there is no form
  pMainLayout->addStretch();
  pMainLayout->addWidget(mpButtonBar);
  setLayout(pMainLayout);
}

/*!
 * \brief PropertyInspector::sizeHint
 * \return
 */
QSize PropertyInspector::sizeHint() const
{
  return QSize(320, 480);
}

/*!
 * \brief PropertyInspector::setModelWidget
 * Shows the selection of the model. Call it again with the same model when its view changes.
 * \param pModelWidget - can be null
 */
void PropertyInspector::setModelWidget(ModelWidget *pModelWidget)
{
  if (pModelWidget && pModelWidget == getModelWidget()) {
    scheduleRefresh();
    return;
  }
  detachForm();
  foreach (const QMetaObject::Connection &connection, mConnections) {
    disconnect(connection);
  }
  mConnections.clear();
  mElementName.clear();
  mClassName.clear();
  mFocusParameterName.clear();
  mpModelWidget = pModelWidget;
  if (pModelWidget) {
    foreach (GraphicsView *pGraphicsView, QList<GraphicsView*>() << pModelWidget->getDiagramGraphicsView() << pModelWidget->getIconGraphicsView()) {
      if (pGraphicsView && pGraphicsView->scene()) {
        mConnections.append(connect(pGraphicsView->scene(), &QGraphicsScene::selectionChanged, this, &PropertyInspector::selectionChanged));
      }
    }
    mConnections.append(connect(pModelWidget, &QObject::destroyed, this, &PropertyInspector::selectionChanged));
    mConnections.append(connect(MainWindow::instance()->getLibraryWidget()->getLibraryTreeModel(), &LibraryTreeModel::modelStateChanged,
                                this, &PropertyInspector::scheduleRefresh));
  }
  scheduleRefresh();
}

/*!
 * \brief PropertyInspector::showEvent
 * Does the work that was skipped while the panel was hidden.
 * \param event
 */
void PropertyInspector::showEvent(QShowEvent *event)
{
  QWidget::showEvent(event);
  if (mRefreshPending) {
    mRefreshTimer.start();
  }
}

/*!
 * \brief PropertyInspector::getModelWidget
 * Returns the current model or null when it is deleted or being deleted.
 * QPointer still points to a widget while its destructor deletes the children, i.e., the scenes, and the model instance is gone then.
 * The meta object of the object is not the one of ModelWidget anymore at that point so the cast fails.
 * \return
 */
ModelWidget* PropertyInspector::getModelWidget() const
{
  return qobject_cast<ModelWidget*>(mpModelWidget.data());
}

/*!
 * \brief PropertyInspector::scheduleRefresh
 * Refreshes the panel soon if it is visible, otherwise when it is shown.
 */
void PropertyInspector::scheduleRefresh()
{
  mRefreshPending = true;
  if (isVisible()) {
    mRefreshTimer.start();
  }
}

/*!
 * \brief PropertyInspector::detachForm
 * Stops the form from using the model instance. Edits that are not applied are discarded.
 */
void PropertyInspector::detachForm()
{
  if (mpElementParameters && !mpElementParameters->isDetached()) {
    ModelWidget *pModelWidget = getModelWidget();
    mpElementParameters->detach(pModelWidget && pModelWidget->getModelInstance() == mpFormModelInstance);
    updateButtons();
  }
}

/*!
 * \brief PropertyInspector::removeForm
 * Removes the form from the panel.
 */
void PropertyInspector::removeForm()
{
  detachForm();
  if (mpElementParameters) {
    mTabText = mpElementParameters->getCurrentTabText();
    mpFormLayout->removeWidget(mpElementParameters);
    mpElementParameters->hide();
    mpElementParameters->deleteLater();
    mpElementParameters = nullptr;
  }
  mEditable = false;
  mpButtonBar->hide();
}

/*!
 * \brief PropertyInspector::setHeader
 * \param pixmap
 * \param title
 * \param caption
 * \param description
 */
void PropertyInspector::setHeader(const QPixmap &pixmap, const QString &title, const QString &caption, const QString &description)
{
  mpIconLabel->setVisible(!pixmap.isNull());
  if (!pixmap.isNull()) {
    QPixmap scaledPixmap = pixmap.scaled(QSize(HeaderIconSize, HeaderIconSize) * devicePixelRatioF(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
    scaledPixmap.setDevicePixelRatio(devicePixelRatioF());
    mpIconLabel->setPixmap(scaledPixmap);
  }
  mpTitleLabel->setText(title);
  mpCaptionLabel->setText(caption);
  mpCaptionLabel->setVisible(!caption.isEmpty());
  mpDescriptionLabel->setText(description);
  mpDescriptionLabel->setVisible(!description.isEmpty());
}

/*!
 * \brief PropertyInspector::setHint
 * \param hint
 */
void PropertyInspector::setHint(const QString &hint)
{
  mpHintLabel->setText(hint);
  mpHintLabel->setVisible(!hint.isEmpty());
}

/*!
 * \brief PropertyInspector::selectionChanged
 * The model instance can be deleted right after this signal so detach the form now and build the new one later.
 */
void PropertyInspector::selectionChanged()
{
  detachForm();
  if (!isVisible()) {
    // do not select an old element again when the panel is shown later
    mElementName.clear();
  }
  scheduleRefresh();
}

/*!
 * \brief PropertyInspector::refresh
 * Shows the current selection.
 */
void PropertyInspector::refresh()
{
  if (!isVisible()) {
    mRefreshPending = true;
    return;
  }
  /* Wait while the user drags an item. A dialog or a menu can belong to the form, which must not be deleted below it. */
  if (QApplication::activeModalWidget() || QApplication::activePopupWidget() || QApplication::mouseButtons() != Qt::NoButton) {
    mRefreshTimer.start();
    return;
  }
  mRefreshPending = false;

  ModelWidget *pModelWidget = getModelWidget();
  LibraryTreeItem *pLibraryTreeItem = pModelWidget ? pModelWidget->getLibraryTreeItem() : nullptr;
  if (!pLibraryTreeItem) {
    removeForm();
    setHeader(QPixmap(), tr("No model open"), "", "");
    setHint(tr("Open a model to see its properties."));
    return;
  }
  ModelInstance::Model *pModelInstance = pModelWidget->getModelInstance();
  if (!pLibraryTreeItem->isModelica() || !pModelInstance || !pModelWidget->getDiagramGraphicsView() || !pModelWidget->getIconGraphicsView()) {
    removeForm();
    mElementName.clear();
    setHeader(QPixmap(), pLibraryTreeItem->getName(), "", "");
    setHint(tr("Properties are only available for Modelica models."));
    return;
  }

  GraphicsView *pGraphicsView = pModelWidget->getIconGraphicsView()->isVisible() ? pModelWidget->getIconGraphicsView() : pModelWidget->getDiagramGraphicsView();
  // Nothing changed since the form was built, keep it with the edits that are not applied yet.
  if (mpElementParameters && !mpElementParameters->isDetached() && mpFormGraphicsView == pGraphicsView && mpFormModelInstance == pModelInstance) {
    return;
  }

  QList<Element*> elements;
  QList<ShapeAnnotation*> shapes;
  foreach (QGraphicsItem *pItem, pGraphicsView->scene()->selectedItems()) {
    if (Element *pElement = dynamic_cast<Element*>(pItem)) {
      elements.append(pElement);
    } else if (ShapeAnnotation *pShapeAnnotation = dynamic_cast<ShapeAnnotation*>(pItem)) {
      shapes.append(pShapeAnnotation);
    }
  }
  const int count = elements.size() + shapes.size();

  /* A redraw can replace the element and lose the selection. Select it again so that the canvas and the panel agree.
   * Selecting it triggers selectionChanged which refreshes again.
   */
  if (count == 0 && !mElementName.isEmpty() && mpFormModelInstance != pModelInstance
      && mClassName.compare(pLibraryTreeItem->getNameStructure()) == 0) {
    Element *pElement = pGraphicsView->getElementObject(mElementName);
    if (pElement && pElement->scene()) {
      pElement->setIgnoreSelection(true);
      pElement->setSelected(true);
      pElement->setIgnoreSelection(false);
      if (pElement->isSelected()) {
        return;
      }
    }
  }

  removeForm();
  if (count == 0) {
    showModel(pModelWidget, pLibraryTreeItem);
  } else if (count > 1) {
    setHeader(QPixmap(), tr("%1 items selected").arg(count), "", "");
    setHint(tr("Select a single block to edit its parameters."));
  } else if (!elements.isEmpty()) {
    showElement(pModelWidget, pGraphicsView, elements.first());
    return;
  } else {
    LineAnnotation *pLineAnnotation = dynamic_cast<LineAnnotation*>(shapes.first());
    if (pLineAnnotation && !pLineAnnotation->isLineShape()) {
      showLine(pLineAnnotation);
    } else {
      setHeader(QPixmap(), tr("Shape"), "", "");
      setHint(tr("Double-click the shape to edit it."));
    }
  }
  mElementName.clear();
  mFocusParameterName.clear();
}

/*!
 * \brief PropertyInspector::showModel
 * Shows the model itself.
 * \param pModelWidget
 * \param pLibraryTreeItem
 */
void PropertyInspector::showModel(ModelWidget *pModelWidget, LibraryTreeItem *pLibraryTreeItem)
{
  setHeader(pLibraryTreeItem->getPixmap(), pLibraryTreeItem->getName(),
            QString("%1 - %2").arg(StringHandler::getModelicaClassType(pLibraryTreeItem->getRestriction()), pLibraryTreeItem->getNameStructure()),
            pModelWidget->getModelInstance()->getComment());
  setHint(tr("Select a block to edit its parameters."));
}

/*!
 * \brief PropertyInspector::showElement
 * Shows the element and the form with its parameters.
 * \param pModelWidget
 * \param pGraphicsView
 * \param pElement
 */
void PropertyInspector::showElement(ModelWidget *pModelWidget, GraphicsView *pGraphicsView, Element *pElement)
{
  ModelInstance::Component *pModelComponent = pElement->getModelComponent();
  LibraryTreeItem *pLibraryTreeItem = pModelWidget->getLibraryTreeItem();
  const bool sameElement = mElementName.compare(pElement->getName()) == 0;
  const QString focusParameterName = sameElement ? mFocusParameterName : QString();
  mFocusParameterName.clear();
  mElementName = pElement->getName();
  mClassName = pLibraryTreeItem->getNameStructure();
  mpFormGraphicsView = pGraphicsView;
  mpFormModelInstance = pModelWidget->getModelInstance();

  // only the icon is loaded until the diagram is shown for the first time
  if (!pModelComponent || !pModelComponent->getModel() || !pModelWidget->isDiagramViewLoaded() || pModelWidget->getModelInstance()->isModelJsonEmpty()) {
    setHeader(QPixmap(), pElement->getName(), pElement->getClassName(), "");
    setHint(tr("The parameters of this block are not available."));
    return;
  }

  const QString className = pModelComponent->getModel()->getName();
  LibraryTreeItem *pClassLibraryTreeItem = MainWindow::instance()->getLibraryWidget()->getLibraryTreeModel()->findLibraryTreeItem(className);
  QString title = pModelComponent->getName();
  if (pModelComponent->getDimensions().isArray()) {
    title.append("[" % pModelComponent->getDimensions().getTypedDimensionsString() % "]");
  }
  const QString comment = pModelComponent->getComment();
  setHeader(pClassLibraryTreeItem ? pClassLibraryTreeItem->getPixmap() : QPixmap(), title, className,
            comment.isEmpty() ? pModelComponent->getModel()->getComment() : comment);

  // same rules as Element::showParameters() and the OK button of ElementParameters
  const bool elementMode = pModelWidget->isElementMode();
  bool inherited = pElement->isInheritedElement();
  if (elementMode && pModelWidget->getModelInstance()->getRootParentElement()) {
    inherited = pModelWidget->getModelInstance()->getRootParentElement()->isExtend();
  }
  mEditable = elementMode || !(pLibraryTreeItem->isSystemLibrary() || pGraphicsView->isVisualizationView());
  if (mEditable) {
    setHint(elementMode && pModelWidget->isComponentModified() ? tr("Applied changes show up after you leave this block.") : QString());
  } else if (pLibraryTreeItem->isSystemLibrary()) {
    setHint(tr("Read-only: this model belongs to a system library."));
  } else {
    setHint(tr("Read-only view."));
  }

  QApplication::setOverrideCursor(Qt::WaitCursor);
  mpElementParameters = new ElementParameters(pModelComponent, pGraphicsView, inherited, false, false, nullptr, nullptr, nullptr, this, true);
  QApplication::restoreOverrideCursor();
  if (!mEditable) {
    mpElementParameters->setReadOnly();
  }
  if (sameElement) {
    mpElementParameters->setCurrentTabText(mTabText);
  }
  // queued so that the widget which emits the signal is done with its own changes
  connect(mpElementParameters, &ElementParameters::edited, this, &PropertyInspector::updateButtons, Qt::QueuedConnection);
  connect(mpElementParameters, &ElementParameters::applyRequested, this, &PropertyInspector::apply, Qt::QueuedConnection);
  mpFormLayout->addWidget(mpElementParameters);
  mpElementParameters->show();
  mpButtonBar->setVisible(mEditable);
  updateButtons();
  if (mEditable && !focusParameterName.isEmpty()) {
    mpElementParameters->focusParameter(focusParameterName);
  }
}

/*!
 * \brief PropertyInspector::showLine
 * Shows the ends of a connection or a transition.
 * \param pLineAnnotation
 */
void PropertyInspector::showLine(LineAnnotation *pLineAnnotation)
{
  if (pLineAnnotation->isInitialState()) {
    setHeader(QPixmap(), tr("Initial state"), "", pLineAnnotation->getStartElementName());
    setHint("");
    return;
  }
  setHeader(QPixmap(), pLineAnnotation->isTransition() ? tr("Transition") : tr("Connection"), "",
            tr("From: %1\nTo: %2").arg(pLineAnnotation->getStartElementName(), pLineAnnotation->getEndElementName()));
  setHint(pLineAnnotation->isTransition() ? tr("Double-click the transition to edit it.") : QString());
}

/*!
 * \brief PropertyInspector::updateButtons
 * Enables the buttons if there is something to apply.
 */
void PropertyInspector::updateButtons()
{
  const bool modified = mEditable && mpElementParameters && !mpElementParameters->isDetached() && mpElementParameters->isModified();
  mpApplyButton->setEnabled(modified);
  mpResetButton->setEnabled(modified);
  mpStatusLabel->setText(modified ? tr("Not applied") : QString());
}

/*!
 * \brief PropertyInspector::apply
 * Applies the edits as one undo command.
 */
void PropertyInspector::apply()
{
  ModelWidget *pModelWidget = getModelWidget();
  if (!pModelWidget || !mEditable || !mpElementParameters || mpElementParameters->isDetached() || !mpElementParameters->isModified()) {
    return;
  }
  mFocusParameterName = mpElementParameters->getFocusedParameterName();
  /* The update redraws the model, which detaches the form through selectionChanged.
   * The form itself is only deleted by refresh() so it is valid until the end of this function.
   */
  mpElementParameters->updateElementParameters();
  if (!mpElementParameters->isDetached() && pModelWidget->isElementMode()) {
    // The model is not redrawn before the user leaves the element so keep showing the applied values.
    mpElementParameters->acceptModifications();
    setHint(tr("Applied changes show up after you leave this block."));
    updateButtons();
    return;
  }
  detachForm();
  scheduleRefresh();
}

/*!
 * \brief PropertyInspector::reset
 * Discards the edits.
 */
void PropertyInspector::reset()
{
  detachForm();
  scheduleRefresh();
}
