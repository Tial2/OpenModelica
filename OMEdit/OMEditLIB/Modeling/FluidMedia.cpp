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

#include "FluidMedia.h"
#include "Commands.h"
#include "ModelWidgetContainer.h"
#include "MainWindow.h"
#include "OMC/OMCProxy.h"

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {

using PortMap = QMap<QString, QString>;

QString packageBinding(const QString &modifier, const QString &name)
{
  static const QRegularExpression binding(
    R"(^redeclare\s+(?:(?:each|final)\s+)*package\s+([A-Za-z_]\w*)\s*=\s*(\.?[A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*)$)");
  const auto match = binding.match(modifier.trimmed());
  return match.captured(1) == name ? match.captured(2) : QString();
}

class FluidGraph
{
public:
  FluidGraph(OMCProxy *omc, const QString &model) : mpOMC(omc), mModel(model)
  {
    for (const auto &element : omc->getElements(model)) {
      mTypes.insert(element.getName(), element.getClassName());
    }
    const int count = omc->getConnectionCount(model);
    for (int i = 1; i <= count; ++i) {
      const auto pair = omc->getNthConnection(model, i);
      if (pair.size() < 2) continue;
      const QString a = mediumOf(pair.at(0));
      const QString b = mediumOf(pair.at(1));
      if (a.isEmpty() || b.isEmpty()) continue;
      mEdges[a].append(b);
      mEdges[b].append(a);
    }
    resolve();
  }

  QMap<QString, QString> changes;
  QStringList warnings;
  int resolved = 0;

private:
  OMCProxy *mpOMC;
  QString mModel;
  QHash<QString, QString> mTypes;
  QHash<QString, PortMap> mPorts;
  QMap<QString, QStringList> mEdges;

  PortMap ports(const QString &type)
  {
    if (mPorts.contains(type)) return mPorts.value(type);
    mPorts.insert(type, {});
    PortMap result;
    for (const auto &base : mpOMC->getInheritedClasses(type)) {
      const auto inherited = ports(base);
      if (inherited.isEmpty()) continue;
      const auto overrides = mpOMC->getExtendsModifierNames(type, base);
      for (auto it = inherited.cbegin(); it != inherited.cend(); ++it) {
        if (!overrides.contains(it.value()) && !overrides.contains(it.key() + ".Medium")) {
          result.insert(it.key(), it.value());
        }
      }
    }
    static const QRegularExpression fluidPort(R"(^Modelica\.Fluid\.Interfaces\.FluidPorts?(?:_[ab])?$)");
    for (const auto &element : mpOMC->getElements(type)) {
      if (!fluidPort.match(element.getClassName()).hasMatch()) continue;
      const QString name = element.getName();
      const QString binding = packageBinding(mpOMC->getElementModifierValue(type, name + ".Medium"), "Medium");
      if (!binding.isEmpty() && !binding.contains('.') && mpOMC->isReplaceable(type + "." + binding)) {
        result.insert(name, binding);
      }
    }
    mPorts[type] = result;
    return result;
  }

  // Distinct medium packages in one component are separate nodes, even when both ports are inlets.
  QString mediumOf(const QString &endpoint)
  {
    static const QRegularExpression port(R"(^([A-Za-z_]\w*)\.([A-Za-z_]\w*)(?:\[\d+\])?$)");
    const auto match = port.match(endpoint);
    if (!match.hasMatch()) return {};
    const auto instance = match.captured(1);
    const auto name = match.captured(2);
    const auto type = mTypes.value(instance);
    if (type.isEmpty()) return {};
    const auto medium = ports(type).value(name);
    if (medium.isEmpty() || !mpOMC->getElementModifierValue(mModel, instance + "." + name + ".Medium").isEmpty()) return {};
    return instance + "." + medium;
  }

  void resolve()
  {
    QSet<QString> seen;
    for (auto it = mEdges.cbegin(); it != mEdges.cend(); ++it) {
      if (seen.contains(it.key())) continue;
      QStringList pending{it.key()}, missing, sources;
      QSet<QString> media;
      bool unsupported = false;
      while (!pending.isEmpty()) {
        const auto node = pending.takeLast();
        if (seen.contains(node)) continue;
        seen.insert(node);
        pending.append(mEdges.value(node));
        const auto modifier = mpOMC->getElementModifierValue(mModel, node);
        if (modifier.isEmpty()) {
          missing.append(node);
        } else {
          const auto binding = packageBinding(modifier, node.section('.', 1));
          if (binding.isEmpty()) unsupported = true;
          media.insert(binding);
          sources.append(node + " = " + (binding.isEmpty() ? modifier : binding));
        }
      }
      if (unsupported || media.size() > 1) {
        warnings.append(QObject::tr("Skipped a circuit with conflicting or unsupported assignments.\n%1").arg(sources.join(", ")));
      } else if (media.isEmpty()) {
        warnings.append(QObject::tr("Set a medium on one of these components first.\n%1").arg(missing.join(", ")));
      } else {
        ++resolved;
        for (const auto &node : missing) changes.insert(node, *media.cbegin());
      }
    }
  }
};

} // namespace

bool FluidMedia::canEdit(ModelWidget *model)
{
  if (!model || model->isElementMode()) return false;
  auto diagram = model->getDiagramGraphicsView();
  // GraphicsView disables dragging while drawing a shape, a wire or a transition.
  if (diagram && (diagram->dragMode() == QGraphicsView::NoDrag || diagram->isVisualizationView())) return false;
  auto item = model->getLibraryTreeItem();
  return item && item->isModelica() && !item->isSystemLibrary() && !item->isReadOnly()
      && (item->getRestriction() == StringHandler::Model || item->getRestriction() == StringHandler::Block);
}

void FluidMedia::propagate(ModelWidget *model)
{
  if (!canEdit(model)) return;
  auto item = model->getLibraryTreeItem();
  if (!model->validateText(&item) || !item || item->getModelWidget() != model || !canEdit(model)) return;
  auto omc = MainWindow::instance()->getOMCProxy();
  const QString name = item->getNameStructure();
  const QString title = QObject::tr("Propagate Fluid Media");
  const FluidGraph graph(omc, name);
  if (graph.changes.isEmpty()) {
    QString message = graph.warnings.join("\n\n");
    if (message.isEmpty()) {
      message = graph.resolved ? QObject::tr("All recognized circuits already have their media assigned.")
                               : QObject::tr("No supported fluid connections were found. Connect Modelica.Fluid ports with replaceable medium packages.");
    }
    QMessageBox::information(model, title, message);
    return;
  }

  QDialog dialog(model);
  dialog.setWindowTitle(title);
  auto layout = new QVBoxLayout(&dialog);
  auto label = new QLabel(QObject::tr("Fill missing media in %1 from its connections. Existing assignments will stay unchanged.").arg(name));
  label->setTextFormat(Qt::PlainText);
  label->setWordWrap(true);
  layout->addWidget(label);
  auto table = new QTreeWidget;
  table->setRootIsDecorated(false);
  table->setStyleSheet("QTreeView::item { padding: 4px 8px; }");
  table->setSelectionMode(QAbstractItemView::NoSelection);
  table->setHeaderLabels({QObject::tr("Component"), QObject::tr("Package"), QObject::tr("Medium")});
  table->header()->setStretchLastSection(false);
  table->header()->setSectionResizeMode(QHeaderView::Interactive);
  table->setColumnWidth(0, 195);
  table->setColumnWidth(1, 135);
  table->header()->setSectionResizeMode(2, QHeaderView::Stretch);
  QMap<QString, QStringList> modifiers;
  for (auto it = graph.changes.cbegin(); it != graph.changes.cend(); ++it) {
    const auto component = it.key().section('.', 0, 0);
    const auto package = it.key().section('.', 1);
    auto row = new QTreeWidgetItem(table, {component, package, it.value()});
    for (int column = 0; column < 3; ++column) row->setToolTip(column, row->text(column));
    modifiers[component].append(QString("redeclare package %1 = %2").arg(package, it.value()));
  }
  layout->addWidget(table);
  if (!graph.warnings.isEmpty()) {
    auto warnings = new QLabel(graph.warnings.join("\n\n"));
    warnings->setTextFormat(Qt::PlainText);
    warnings->setWordWrap(true);
    layout->addWidget(warnings);
  }
  auto buttons = new QDialogButtonBox(QDialogButtonBox::Apply | QDialogButtonBox::Cancel);
  buttons->button(QDialogButtonBox::Apply)->setDefault(true);
  QObject::connect(buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, &dialog, &QDialog::accept);
  QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  layout->addWidget(buttons);
  dialog.resize(550, 420);
  if (!dialog.exec()) return;

  const auto before = model->createModelInfo();
  const int snapshot = omc->storeAST();
  for (auto it = modifiers.cbegin(); it != modifiers.cend(); ++it) {
    if (!omc->setElementModifierValue(name, it.key(), it.value().join(", "))) {
      omc->restoreAST(snapshot);
      QMessageBox::warning(model, title, QObject::tr("Could not assign the medium on %1.").arg(it.key()));
      return;
    }
  }
  model->getUndoStack()->push(new OMCUndoCommand(item, before, model->createModelInfo(), title));
  model->updateModelText();
}
