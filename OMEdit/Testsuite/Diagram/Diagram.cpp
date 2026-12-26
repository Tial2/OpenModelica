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

#include "Diagram.h"
#include "Modeling/CanvasTools.h"
#include "Modeling/ModelWidgetContainer.h"
#include "Modeling/Commands.h"
#include "Annotations/LineAnnotation.h"
#include <QToolButton>
#include <QTemporaryDir>
#include "Util.h"
#include "MainWindow.h"
#include "Modeling/LibraryTreeWidget.h"

OMEDITTEST_MAIN(Diagram)

void Diagram::initTestCase()
{
  QVector<QPair<QString, QString> > libraries;
  libraries.append(qMakePair(QString("Modelica"), QString("default")));
  MainWindow::instance()->getLibraryWidget()->getLibraryTreeModel()->addModelicaLibraries(libraries);
}

void Diagram::chuaCircuit()
{
  LibraryTreeItem *pLibraryTreeItem = MainWindow::instance()->getLibraryWidget()->getLibraryTreeModel()->findLibraryTreeItem("Modelica.Electrical.Analog.Examples.ChuaCircuit");
  if (!pLibraryTreeItem) {
    QFAIL("Failed to find Modelica.Electrical.Analog.Examples.ChuaCircuit. Makesure MSL is loaded.");
  }
  if (!Util::expandLibraryTreeItemParentHierarchy(pLibraryTreeItem)) {
    QFAIL("Expanding to Modelica.Electrical.Analog.Examples failed.");
  }

  // Open the Modelica.Electrical.Analog.Examples.ChuaCircuit diagram.
  QModelIndex modelIndex = MainWindow::instance()->getLibraryWidget()->getLibraryTreeModel()->libraryTreeItemIndex(pLibraryTreeItem);
  QModelIndex proxyIndex = MainWindow::instance()->getLibraryWidget()->getLibraryTreeProxyModel()->mapFromSource(modelIndex);
  MainWindow::instance()->getLibraryWidget()->getLibraryTreeView()->libraryTreeItemDoubleClicked(proxyIndex);
}

void Diagram::canvasTools()
{
  QTemporaryDir directory;
  QVERIFY(directory.isValid());
  QFile file(directory.filePath("CanvasExample.mo"));
  QVERIFY(file.open(QIODevice::WriteOnly));
  file.write(R"(model CanvasExample
    annotation(Diagram(graphics={Line(points={{-70,0},{70,0}}),
      Line(points={{-20,-60},{-20,60}}),Line(points={{30,-60},{30,60}}),
      Text(extent={{-80,80},{80,60}},textString="Test label")}),
      Documentation(info="<html>Canvas example</html>"));
  end CanvasExample;)");
  file.close();
  auto library = MainWindow::instance()->getLibraryWidget();
  library->openFile(file.fileName());
  auto tree = library->getLibraryTreeModel();
  auto item = tree->findLibraryTreeItem("CanvasExample");
  QVERIFY(item);
  tree->showModelWidget(item);
  auto model = item->getModelWidget();
  QVERIFY(model);
  auto view = model->getDiagramGraphicsView();
  QVERIFY(view);
  model->getDiagramViewToolButton()->setChecked(true);
  QCoreApplication::processEvents();
  QCOMPARE(model->getTextViewToolButton()->text(), QString("Code"));
  QCOMPARE(view->getShapesList().size(), 4);
  auto line = dynamic_cast<LineAnnotation*>(view->getShapesList().first());
  QVERIFY(line);
  const auto left = view->mapFromScene(QPointF(-55, 0));
  const auto top = view->mapFromScene(QPointF(-20, 40));
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, left);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::ControlModifier, top);
  QCOMPARE(view->scene()->selectedItems().size(), 2);
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::ShiftModifier, top);
  QVERIFY(view->isPanning());
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::ShiftModifier, top);
  QVERIFY(!view->isPanning());
  QCOMPARE(view->scene()->selectedItems().size(), 2);
  view->clearSelection();
  const auto before = line->getOMCShapeAnnotation();
  CanvasTools::trimLine(view, left);
  QCOMPARE(line->mapToScene(line->getPoints().at(0)), QPointF(-20, 0));
  model->getUndoStack()->undo();
  QCOMPARE(line->getOMCShapeAnnotation(), before);
  MainWindow::instance()->getLineShapeAction()->trigger();
  const auto count = model->getUndoStack()->count();
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, top);
  QVERIFY(view->isCreatingLineShape());
  QTest::keyClick(view, Qt::Key_Escape);
  QVERIFY(!view->isCreatingLineShape());
  QCOMPARE(model->getUndoStack()->count(), count);
  QCOMPARE(view->getShapesList().size(), 4);
  model->showDocumentationView();
  QCoreApplication::processEvents();
  tree->unloadClass(item, false);
}

void Diagram::cleanupTestCase()
{
  auto tree = MainWindow::instance()->getLibraryWidget()->getLibraryTreeModel();
  if (auto item = tree->findLibraryTreeItem("CanvasExample")) tree->unloadClass(item, false);
  MainWindow::instance()->close();
}
