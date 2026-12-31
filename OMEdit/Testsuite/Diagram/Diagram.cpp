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
#include "Modeling/FluidMedia.h"
#include "Plotting/DiagramPlayback.h"
#include <limits>
#include "OMC/OMCProxy.h"
#include "Modeling/ModelWidgetContainer.h"
#include "Modeling/Commands.h"
#include "Annotations/LineAnnotation.h"
#include "Annotations/TextAnnotation.h"
#include "Element/Element.h"
#include <QAction>
#include <QDialog>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QTimer>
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

void Diagram::flowDirection()
{
  const auto missing = std::numeric_limits<double>::quiet_NaN();
  QCOMPARE(DiagramPlayback::connectionFlow(-2, 2, 1, 1), 2.0);
  QCOMPARE(DiagramPlayback::connectionFlow(2, -2, 1, 1), -2.0);
  QCOMPARE(DiagramPlayback::connectionFlow(0, 0, 1, 1), 0.0);
  QCOMPARE(DiagramPlayback::connectionFlow(-2, 0, 2, 1), 0.0);
  QCOMPARE(DiagramPlayback::connectionFlow(0, -2, 1, 2), 0.0);
  QCOMPARE(DiagramPlayback::connectionFlow(-2, 0.5, 2, 1), 0.5);
  QCOMPARE(DiagramPlayback::connectionFlow(-2, 2, 2, 2), 0.0);
  QCOMPARE(DiagramPlayback::connectionFlow(1, 1, 1, 1), 0.0);
  QCOMPARE(DiagramPlayback::connectionFlow(missing, -1, 1, 1), -1.0);
  QCOMPARE(DiagramPlayback::connectionFlow(missing, missing, 1, 1), 0.0);
}

void Diagram::quickStart()
{
  auto main = MainWindow::instance();
  auto action = main->findChild<QAction*>("OpenQuickStart");
  QVERIFY(action);
  action->trigger();
  auto guide = main->findChild<QDialog*>("OMEditQuickStart");
  QVERIFY(guide && guide->isVisible() && !guide->isModal());
  auto topics = guide->findChild<QListWidget*>("GuideTopics");
  auto search = guide->findChild<QLineEdit*>("GuideSearch");
  auto title = guide->findChild<QLabel*>("GuideTitle");
  auto image = guide->findChild<QWidget*>("GuideIllustration");
  auto save = guide->findChild<QPushButton*>("GuideSaveExample");
  QVERIFY(topics && search && title && image && save);

  const QString path = ":/Resources/QuickStart/";
  QFile file(path + "guide.json");
  QVERIFY(file.open(QIODevice::ReadOnly));
  const auto pages = QJsonDocument::fromJson(file.readAll()).array();
  QVERIFY(!pages.isEmpty());
  QCOMPARE(topics->count(), int(pages.size()));
  for (int i = 0; i < topics->count(); ++i) {
    topics->setCurrentRow(i);
    const auto page = pages.at(i).toObject();
    QCOMPARE(title->text(), page.value("title").toString());
    QVERIFY(!page.value("steps").toArray().isEmpty());
    QVERIFY(!page.value("example").toString().isEmpty());
    QVERIFY(!page.value("difference").toString().isEmpty());
    QVERIFY(image->isVisible() && !image->accessibleName().isEmpty());
    QCOMPARE(save->isVisible(), page.contains("model"));
    if (save->isVisible()) {
      QVERIFY(QFile::exists(path + page.value("model").toString()));
    }
  }
  search->setText("no_such_topic");
  QVERIFY(!title->isVisible() && !save->isVisible());
  search->setText("pressure :.2e");
  QVERIFY(title->isVisible() && topics->currentItem());
  QCOMPARE(topics->currentItem()->text(), QString("Labels"));
  search->clear();
  guide->close();
  action->trigger();
  QVERIFY(guide->isVisible());
  QCOMPARE(main->findChildren<QDialog*>("OMEditQuickStart").size(), 1);
  guide->close();
}

void Diagram::openStandaloneFile()
{
  QTemporaryDir directory;
  QVERIFY(directory.isValid());
  const auto writeClass = [&directory](const QString &name, const QByteArray &text) {
    QFile file(directory.filePath(name + ".mo"));
    return file.open(QIODevice::WriteOnly) && file.write(text) == text.size();
  };
  QVERIFY(writeClass("LocalMedium", "package LocalMedium constant Real v = 2; end LocalMedium;"));
  QVERIFY(writeClass("LocalLeaf", "model LocalLeaf Real x = 1; end LocalLeaf;"));
  QVERIFY(writeClass("LocalBlock", "model LocalBlock LocalLeaf leaf; end LocalBlock;"));
  QVERIFY(writeClass("Unrelated", "model Unrelated end Unrelated;"));
  QVERIFY(writeClass("LocalRig", "model LocalRig replaceable package Medium = LocalMedium; "
                     "LocalBlock block1; Real x = Medium.v; end LocalRig;"));
  auto library = MainWindow::instance()->getLibraryWidget();
  auto tree = library->getLibraryTreeModel();
  auto tabs = MainWindow::instance()->getModelWidgetContainer();
  const int count = tabs->subWindowList().size();
  const auto path = directory.filePath("LocalRig.mo");
  library->openFile(path);
  auto item = tree->findLibraryTreeItemOneLevel("LocalRig");
  QVERIFY(item && item->getModelWidget());
  QCOMPARE(tabs->getCurrentModelWidget(), item->getModelWidget());
  QCOMPARE(tabs->subWindowList().size(), count + 1);
  QVERIFY(tree->findLibraryTreeItemOneLevel("LocalMedium"));
  QVERIFY(tree->findLibraryTreeItemOneLevel("LocalBlock"));
  QVERIFY(tree->findLibraryTreeItemOneLevel("LocalLeaf"));
  QVERIFY(!tree->findLibraryTreeItemOneLevel("Unrelated"));

  auto original = item->getModelWidget();
  original->getTextViewToolButton()->setChecked(true);
  bool warned = false;
  QTimer dismiss;
  connect(&dismiss, &QTimer::timeout, &dismiss, [&warned]() {
    if (auto dialog = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
      warned = true;
      dialog->accept();
    }
  });
  dismiss.start(10);
  library->openFile(directory.filePath("LocalBlock.mo"));
  QCOMPARE(tabs->subWindowList().size(), count + 2);
  library->openFile(path);
  QVERIFY(!warned);
  QCOMPARE(tabs->getCurrentModelWidget(), original);
  QVERIFY(original->getTextViewToolButton()->isChecked());
  QCOMPARE(tabs->subWindowList().size(), count + 2);

  QVERIFY(writeClass("Other", "model LocalRig end LocalRig;"));
  library->openFile(directory.filePath("Other.mo"));
  dismiss.stop();
  QVERIFY(warned);
  QCOMPARE(tree->findLibraryTreeItemOneLevel("LocalRig"), item);
  QCOMPARE(item->getModelWidget(), original);
  for (const auto name : {"LocalRig", "LocalBlock", "LocalLeaf", "LocalMedium"}) {
    tree->unloadClass(tree->findLibraryTreeItemOneLevel(name), false);
  }
}

void Diagram::numericLabels()
{
  QTemporaryDir directory;
  QFile file(directory.filePath("NumericLabels.mo"));
  QVERIFY(file.open(QIODevice::WriteOnly));
  file.write(R"(model NumericLabels
    parameter Real gain = 2;
    annotation(Diagram(graphics={Text(extent={{-80,-10},{80,10}},textString="t = %[time]")}));
  end NumericLabels;)");
  file.close();
  auto library = MainWindow::instance()->getLibraryWidget();
  library->openFile(file.fileName());
  auto tree = library->getLibraryTreeModel();
  auto item = tree->findLibraryTreeItemOneLevel("NumericLabels");
  QVERIFY(item && item->getModelWidget());
  auto view = item->getModelWidget()->getDiagramGraphicsView();
  item->getModelWidget()->getDiagramViewToolButton()->setChecked(true);
  QCoreApplication::processEvents();
  QCOMPARE(view->getShapesList().size(), 1);
  auto label = dynamic_cast<TextAnnotation*>(view->getShapesList().first());
  QVERIFY(label);
  const auto saved = label->getOMCShapeAnnotation();
  QVERIFY(label->updateResultLabel(0.25));
  QCOMPARE(label->getTextString(), QString("t = 0.25"));
  QCOMPARE(label->getOMCShapeAnnotation(), saved);
  label->updateTextString();
  QCOMPARE(label->getTextString(), QString("t = %[time]"));

  label->setTextString("%gain | %gain:.2f | %{(gain-3)*-2:.0f} | %{gain/1e3:.2g}");
  label->updateTextString();
  QCOMPARE(label->getTextString(), QString("2 | 2.00 | 2 | 0.002"));
  const QString pattern = "Gain %gain:.1f at %[time:.3f] s, %[time*100:.1f]%%, %[time^2+2*gain:.2f]";
  label->setTextString(pattern);
  QVERIFY(label->updateResultLabel(0.25));
  QCOMPARE(label->getTextString(), QString("Gain 2.0 at 0.250 s, 25.0%, 4.06"));
  QVERIFY(label->updateResultLabel(1));
  QCOMPARE(label->getTextString(), QString("Gain 2.0 at 1.000 s, 100.0%, 5.00"));
  QCOMPARE(label->textTemplate(), pattern);
  label->setTextString("%[time/0] | %[time+1x] | %[time:.2e] | %{2^3^2} | %[time-273.15:.2f]");
  QVERIFY(label->updateResultLabel(1));
  QCOMPARE(label->getTextString(), QString("[time/0] | [time+1x] | 1.00e+00 | 512 | -272.15"));
  tree->unloadClass(item, false);
}

void Diagram::branchConnection()
{
  QTemporaryDir directory;
  QFile file(directory.filePath("WireBranch.mo"));
  QVERIFY(file.open(QIODevice::WriteOnly));
  file.write(R"(model WireBranch
    Modelica.Blocks.Sources.Constant a(k=1) annotation(Placement(transformation(origin={-70,40},extent={{-10,-10},{10,10}})));
    Modelica.Blocks.Math.Gain b(k=2) annotation(Placement(transformation(origin={60,40},extent={{-10,-10},{10,10}})));
    Modelica.Blocks.Math.Gain c(k=3) annotation(Placement(transformation(origin={60,-30},extent={{-24,-17},{24,17}})));
  equation
    connect(b.u,a.y) annotation(Line(points={{48,40},{-59,40}},color={0,0,127},thickness=0.5));
  end WireBranch;)");
  file.close();
  auto library = MainWindow::instance()->getLibraryWidget();
  library->openFile(file.fileName());
  auto tree = library->getLibraryTreeModel();
  auto item = tree->findLibraryTreeItemOneLevel("WireBranch");
  QVERIFY(item && item->getModelWidget());
  auto model = item->getModelWidget();
  auto view = model->getDiagramGraphicsView();
  model->getDiagramViewToolButton()->setChecked(true);
  QCoreApplication::processEvents();
  auto b = view->getElementObject("b");
  auto c = view->getElementObject("c");
  QVERIFY(b && c);
  QCOMPARE(b->sceneBoundingRect().size(), c->sceneBoundingRect().size());
  auto button = view->findChild<QToolButton*>("BranchConnection");
  QVERIFY(button);
  const auto tap = view->mapFromScene(QPointF(-20, 40));
  for (int i = 0; i < 2; ++i) {
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, tap);
    QTRY_VERIFY(button->isVisible());
    QTest::mouseClick(button, Qt::LeftButton);
    QVERIFY(view->isCreatingConnection());
    if (i == 0) {
      QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(QPointF(48, 40)));
      QVERIFY(view->isCreatingConnection());
      QTest::keyClick(view, Qt::Key_Escape);
      QCOMPARE(view->getConnectionsList().size(), 1);
    }
  }
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(QPointF(48, -30)));
  QCOMPARE(view->getConnectionsList().size(), 2);
  auto branch = view->getConnectionsList().last();
  QVERIFY(branch->flags().testFlag(QGraphicsItem::ItemIsSelectable));
  QCOMPARE(branch->getStartElementName(), QString("a.y"));
  QCOMPARE(branch->getEndElementName(), QString("c.u"));
  QCOMPARE(branch->getLineThickness(), 0.5);
  QCOMPARE(branch->getPoints().at(1), QPointF(-20, 40));
  model->getUndoStack()->undo();
  QCOMPARE(view->getConnectionsList().size(), 1);
  model->getUndoStack()->redo();
  QCOMPARE(view->getConnectionsList().size(), 2);
  model->getUndoStack()->undo();
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(QPointF(48, -30)));
  QVERIFY(view->isCreatingConnection());
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, tap);
  QCOMPARE(view->getConnectionsList().size(), 2);
  auto joined = view->getConnectionsList().last();
  QCOMPARE(joined->getStartElementName(), QString("a.y"));
  QCOMPARE(joined->getEndElementName(), QString("c.u"));
  QCOMPARE(joined->getPoints().at(1), QPointF(-20, 40));
  model->getUndoStack()->undo();
  auto straight = view->getConnectionsList().first();
  const QVector<QPointF> original = straight->getPoints();
  const auto moved = view->mapFromScene(QPointF(-20, 20));
  QTest::mousePress(view->viewport(), Qt::LeftButton, Qt::NoModifier, tap);
  QTest::mouseMove(view->viewport(), moved);
  QTest::mouseRelease(view->viewport(), Qt::LeftButton, Qt::NoModifier, moved);
  QCOMPARE(straight->getPoints().size(), 4);
  QCOMPARE(straight->getPoints().at(0), original.first());
  QCOMPARE(straight->getPoints().at(1).y(), 20.0);
  QCOMPARE(straight->getPoints().at(3), original.last());
  model->getUndoStack()->undo();
  QCOMPARE(QVector<QPointF>(straight->getPoints()), original);
  tree->unloadClass(item, false);
}

void Diagram::propagateMedia()
{
  QTemporaryDir directory;
  QFile file(directory.filePath("MediaExample.mo"));
  QVERIFY(file.open(QIODevice::WriteOnly));
  file.write(R"(model MediaExample
    package Water = Modelica.Media.Water.StandardWater;
    Modelica.Fluid.Sources.FixedBoundary source(nPorts=1, redeclare package Medium=Modelica.Media.Water.StandardWater);
    Modelica.Fluid.Pipes.StaticPipe pipe(length=5, diameter=0.1);
    Modelica.Fluid.Sensors.Pressure sensor;
    Modelica.Fluid.Sensors.Pressure taps[2];
    Modelica.Fluid.Sensors.Pressure manual(redeclare package Medium=Water);
    Modelica.Fluid.Sources.FixedBoundary left(nPorts=1, redeclare package Medium=Modelica.Media.Water.StandardWater);
    Modelica.Fluid.Sources.FixedBoundary right(nPorts=1, redeclare package Medium=Modelica.Media.Air.SimpleAir);
    Modelica.Fluid.Pipes.StaticPipe conflict(length=2, diameter=0.1);
  equation
    connect(pipe.port_b,sensor.port);
    connect(pipe.port_b,manual.port);
    connect(pipe.port_b,taps[1].port);
    connect(pipe.port_b,taps[2].port);
    connect(source.ports[1],pipe.port_a);
    connect(left.ports[1],conflict.port_a);
    connect(right.ports[1],conflict.port_b);
  end MediaExample;)");
  file.close();
  auto library = MainWindow::instance()->getLibraryWidget();
  library->openFile(file.fileName());
  auto tree = library->getLibraryTreeModel();
  auto item = tree->findLibraryTreeItemOneLevel("MediaExample");
  QVERIFY(item && item->getModelWidget());
  auto model = item->getModelWidget();
  auto omc = MainWindow::instance()->getOMCProxy();
  int rows = 0;
  QTimer::singleShot(0, model, [&rows]() {
    auto dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
    if (!dialog) return;
    auto table = dialog->findChild<QTreeWidget*>();
    auto buttons = dialog->findChild<QDialogButtonBox*>();
    if (table && buttons && buttons->button(QDialogButtonBox::Apply)) {
      rows = table->topLevelItemCount();
      buttons->button(QDialogButtonBox::Apply)->click();
    } else {
      dialog->reject();
    }
  });
  FluidMedia::propagate(model);
  QCOMPARE(rows, 3);
  QCOMPARE(omc->getElementModifierValue("MediaExample", "pipe.length"), QString("5"));
  QVERIFY(omc->getElementModifierValue("MediaExample", "sensor.Medium").endsWith("StandardWater"));
  QVERIFY(omc->getElementModifierValue("MediaExample", "taps.Medium").contains("each package"));
  const auto tracked = FluidMedia::automaticMedia(model);
  QVERIFY(tracked.contains("pipe.Medium="));
  QVERIFY(tracked.contains("sensor.Medium="));
  QVERIFY(!tracked.contains("manual.Medium="));
  QVERIFY(!tracked.contains("source.Medium="));
  QVERIFY(omc->getElementModifierValue("MediaExample", "conflict.Medium").isEmpty());
  model->getUndoStack()->undo();
  QVERIFY(omc->getElementModifierValue("MediaExample", "sensor.Medium").isEmpty());
  QVERIFY(FluidMedia::automaticMedia(model).isEmpty());
  model->getUndoStack()->redo();
  QCOMPARE(FluidMedia::automaticMedia(model), tracked);
  QVERIFY(omc->setElementModifierValue("MediaExample", "sensor", "redeclare package Medium = Modelica.Media.Air.SimpleAir"));
  QVERIFY(FluidMedia::synchronize(model));
  QVERIFY(!FluidMedia::automaticMedia(model).contains("sensor.Medium="));
  QVERIFY(omc->getElementModifierValue("MediaExample", "sensor.Medium").endsWith("SimpleAir"));
  QVERIFY(omc->getElementModifierValue("MediaExample", "pipe.Medium").endsWith("StandardWater"));
  tree->unloadClass(item, false);
}

void Diagram::canvasTools()
{
  QTemporaryDir directory;
  QVERIFY(directory.isValid());
  QFile file(directory.filePath("CanvasExample.mo"));
  QVERIFY(file.open(QIODevice::WriteOnly));
  file.write(R"(model CanvasExample
    Modelica.Blocks.Sources.Constant a(k=1) annotation(Placement(transformation(origin={-70,-80},extent={{-10,-10},{10,10}})));
    Modelica.Blocks.Math.Gain b(k=2) annotation(Placement(transformation(origin={0,-80},extent={{-10,-10},{10,10}})));
    Modelica.Blocks.Math.Gain c(k=3) annotation(Placement(transformation(origin={70,-80},extent={{-10,-10},{10,10}})));
  equation
    connect(a.y,b.u) annotation(Line(points={{-59,-80},{-12,-80}}, color={0,0,127}));
    connect(b.y,c.u) annotation(Line(points={{11,-80},{58,-80}}, color={237,64,43}));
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
  const auto label = view->mapFromScene(QPointF(0, 70));
  QTest::mouseDClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, label);
  auto editor = view->viewport()->findChild<QPlainTextEdit*>();
  QVERIFY(editor);
  QCOMPARE(editor->toPlainText(), QString("Test label"));
  QTest::keyClicks(editor, "Cancelled");
  QTest::keyClick(editor, Qt::Key_Escape);
  QCOMPARE(model->getUndoStack()->count(), count);
  const auto wires = view->getConnectionsList();
  QCOMPARE(wires.size(), 2);
  const auto first = view->mapFromScene(QPointF(-35, -80));
  const auto second = view->mapFromScene(QPointF(34, -80));
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, first);
  QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::ControlModifier, second);
  QCOMPARE(view->scene()->selectedItems().size(), 2);
  auto bar = view->findChild<QFrame*>("GraphicsViewQuickBar");
  QVERIFY(bar);
  QTRY_VERIFY(!bar->isHidden() && bar->height() > bar->width());
  QVERIFY(qAbs(bar->geometry().center().x() - second.x()) < qAbs(bar->geometry().center().x() - first.x()));
  QAction *width = nullptr;
  for (auto button : bar->findChildren<QToolButton*>()) {
    if (button->isHidden() || !button->menu()) continue;
    QVERIFY(!button->icon().isNull());
    for (auto action : button->menu()->actions()) {
      if (action->text() == "1 mm") width = action;
    }
  }
  QVERIFY(width);
  width->trigger();
  for (auto wire : view->getConnectionsList()) QCOMPARE(wire->getLineThickness(), 1.0);
  model->getUndoStack()->undo();
  for (auto wire : view->getConnectionsList()) QCOMPARE(wire->getLineThickness(), 0.25);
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
