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

#ifndef PROPERTYINSPECTOR_H
#define PROPERTYINSPECTOR_H

#include <QList>
#include <QMetaObject>
#include <QPointer>
#include <QTimer>
#include <QWidget>

class Element;
class ElementParameters;
class GraphicsView;
class Label;
class LibraryTreeItem;
class LineAnnotation;
class ModelWidget;
class QPixmap;
class QPushButton;
class QVBoxLayout;

/*!
 * \class PropertyInspector
 * \brief Side panel that shows the selected item of the current model and edits the parameters of a selected block.
 *
 * The form holds pointers into the model instance, which is deleted whenever the model is redrawn.
 * A redraw first removes the selected item from its scene, so QGraphicsScene::selectionChanged arrives while the old
 * instance is still alive. The form is detached right there and built again later from the name of the element.
 */
class PropertyInspector : public QWidget
{
  Q_OBJECT
public:
  explicit PropertyInspector(QWidget *pParent = nullptr);
  virtual QSize sizeHint() const override;
public slots:
  void setModelWidget(ModelWidget *pModelWidget);
protected:
  virtual void showEvent(QShowEvent *event) override;
private:
  QTimer mRefreshTimer;
  bool mRefreshPending = true;
  // QObject instead of ModelWidget, see getModelWidget().
  QPointer<QObject> mpModelWidget;
  QList<QMetaObject::Connection> mConnections;
  ElementParameters *mpElementParameters = nullptr;
  // only compared, never dereferenced
  const void *mpFormGraphicsView = nullptr;
  const void *mpFormModelInstance = nullptr;
  // the element that is shown, used to find it again after the model is redrawn
  QString mElementName;
  QString mClassName;
  QString mTabText;
  QString mFocusParameterName;
  bool mEditable = false;
  Label *mpIconLabel;
  Label *mpTitleLabel;
  Label *mpCaptionLabel;
  Label *mpDescriptionLabel;
  Label *mpHintLabel;
  QVBoxLayout *mpFormLayout;
  QWidget *mpButtonBar;
  Label *mpStatusLabel;
  QPushButton *mpResetButton;
  QPushButton *mpApplyButton;

  ModelWidget* getModelWidget() const;
  void scheduleRefresh();
  void detachForm();
  void removeForm();
  void setHeader(const QPixmap &pixmap, const QString &title, const QString &caption, const QString &description);
  void setHint(const QString &hint);
  void showModel(ModelWidget *pModelWidget, LibraryTreeItem *pLibraryTreeItem);
  void showElement(ModelWidget *pModelWidget, GraphicsView *pGraphicsView, Element *pElement);
  void showLine(LineAnnotation *pLineAnnotation);
private slots:
  void selectionChanged();
  void refresh();
  void updateButtons();
  void apply();
  void reset();
};

#endif // PROPERTYINSPECTOR_H
