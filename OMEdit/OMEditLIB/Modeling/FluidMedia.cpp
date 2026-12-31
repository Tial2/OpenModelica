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
#include "Annotations/LineAnnotation.h"
#include "Util/Utilities.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QMdiSubWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {

using Bindings = QMap<QString, QString>;

const QString autoTag = "__OpenModelica_AutoMedia";
const QString enabledKey = "fluid/propagate";
const QString colorsKey = "fluid/colorsEnabled";

bool enabled(const QString &key)
{
  return Utilities::getApplicationSettings()->value(key, true).toBool();
}

Bindings parseBindings(const QString &text)
{
  static const QRegularExpression entry(R"(^([A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*)=(\.?[A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*)$)");
  Bindings values;
  for (const auto &part : text.split(',', Qt::SkipEmptyParts)) {
    const auto match = entry.match(part.trimmed());
    if (match.hasMatch()) values.insert(match.captured(1), match.captured(2));
  }
  return values;
}

QString serialize(const Bindings &values)
{
  QStringList parts;
  for (auto it = values.cbegin(); it != values.cend(); ++it) parts.append(it.key() + "=" + it.value());
  return parts.join(',');
}

QString packageBinding(const QString &modifier, const QString &name)
{
  static const QRegularExpression binding(
    R"(^redeclare\s+(?:(?:each|final)\s+)*package\s+([A-Za-z_]\w*)\s*=\s*(\.?[A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*)$)");
  const auto match = binding.match(modifier.trimmed());
  return match.captured(1) == name ? match.captured(2) : QString();
}

bool standardPort(const QString &type)
{
  static const QRegularExpression fluidPort(R"(^Modelica\.Fluid\.Interfaces\.FluidPorts?(?:_[ab])?$)");
  return fluidPort.match(type).hasMatch();
}

bool fluidConnector(ModelInstance::Model *type)
{
  if (!type) return false;
  if (standardPort(type->getName())) return true;
  for (auto element : type->getElements()) {
    if (element->isExtend() && fluidConnector(element->getModel())) return true;
  }
  return false;
}

bool hasFluid(ModelWidget *model)
{
  if (!model || !model->getDiagramGraphicsView() || !model->getLibraryTreeItem()->isModelica()) return false;
  for (auto line : model->getDiagramGraphicsView()->getConnectionsList()) {
    if (FluidMedia::isFluidLine(line)) return true;
  }
  return false;
}

QString colorKey(const QString &fluid)
{
  return "fluid/colors/" + fluid;
}

QColor defaultColor(const QString &fluid)
{
  if (fluid.startsWith("Modelica.Media.Water.")) return QColor("#55aaff");
  static const QColor palette[] = {"#2f98e9", "#f49532", "#2db995", "#b487eb", "#ec647c", "#1ab9cd", "#cc9c26", "#749cdf"};
  unsigned index = 0;
  for (QChar ch : fluid) index = index * 31 + ch.unicode();
  return palette[index % 8];
}

QColor colorFor(const QString &fluid)
{
  return Utilities::getApplicationSettings()->value(colorKey(fluid), defaultColor(fluid)).value<QColor>();
}

struct Circuit {
  QStringList nodes;
  QStringList endpoints;
  QStringList sources;
  QString medium;
  QString fluid;
  QString warning;
  bool conflict = false;
  bool dynamic = false;
};

struct Port {
  QString package;
  QString fixed;
};

struct TypeInfo {
  QMap<QString, Port> ports;
  QString selector;
  Bindings expected;
};

class FluidGraph
{
public:
  FluidGraph(ModelWidget *model, LineAnnotation *extra = nullptr, const QString &copied = {})
    : omc(MainWindow::instance()->getOMCProxy()), name(model->getLibraryTreeItem()->getNameStructure())
  {
    for (const auto &e : omc->getElements(name)) types.insert(e.getName(), e.getClassName());
    if (model->getModelInstance()) {
      for (auto e : model->getModelInstance()->getComponents()) {
        if (e->getDimensions().isArray()) arrays.insert(e->getName());
      }
    }
    original = parseBindings(FluidMedia::automaticMedia(model));
    auto tracked = original;
    const auto pasted = parseBindings(copied);
    for (auto it = pasted.cbegin(); it != pasted.cend(); ++it) {
      if (!tracked.contains(it.key())) tracked.insert(it.key(), it.value());
    }
    // A user edit to a generated redeclaration takes ownership of that package.
    for (auto it = tracked.cbegin(); it != tracked.cend(); ++it) {
      if (types.contains(it.key().section('.', 0, 0)) && binding(it.key()) == it.value() && !fixed.contains(it.key())) {
        automatic.insert(it.key(), it.value());
        edges[it.key()];
      }
    }
    expected = parseBindings(omc->getNamedAnnotation(name, "__OpenModelica_ExpectedFluids"));
    const int count = omc->getConnectionCount(name);
    for (int i = 1; i <= count; ++i) {
      const auto pair = omc->getNthConnection(name, i);
      if (pair.size() >= 2) connectPorts(pair.at(0), pair.at(1));
    }
    if (extra) connectPorts(extra->getStartElementName(), extra->getEndElementName());
    for (auto line : model->getDiagramGraphicsView()->getConnectionsList()) {
      if (FluidMedia::isFluidLine(line) && !known.contains(line->getStartElementName()) && !known.contains(line->getEndElementName())) {
        warnings.append(QObject::tr("Unsupported fluid connection between %1 and %2.")
                        .arg(line->getStartElementName(), line->getEndElementName()));
      }
    }
    resolve();
  }

  QList<Circuit> circuits;
  QHash<QString, int> circuitOf;
  Bindings changes, automatic, assignments;
  QStringList warnings;
  QSet<QString> fixed;

  bool apply(const QString &endpoint = {})
  {
    Bindings next = automatic;
    QMap<QString, QStringList> modifiers;
    for (auto it = changes.cbegin(); it != changes.cend(); ++it) {
      if (!endpoint.isEmpty() && circuitOf.value(endpoint, -1) != nodeCircuit.value(it.key(), -2)) continue;
      const auto component = it.key().section('.', 0, 0);
      const auto package = it.key().section('.', 1);
      const auto prefix = arrays.contains(component) ? "redeclare each package " : "redeclare package ";
      modifiers[component].append(prefix + package + " = " + it.value());
      next.insert(it.key(), it.value());
    }
    if (next == original && modifiers.isEmpty()) return false;
    const int snapshot = omc->storeAST();
    bool ok = true;
    for (auto it = modifiers.cbegin(); it != modifiers.cend() && ok; ++it) {
      ok = omc->setElementModifierValue(name, it.key(), it.value().join(", "));
    }
    if (ok && next != original) {
      ok = omc->addClassAnnotation(name, "annotate=" + autoTag + "(\"" + serialize(next) + "\")");
    }
    if (!ok) {
      omc->restoreAST(snapshot);
      QMessageBox::warning(MainWindow::instance(), QObject::tr("Fluid circuits"),
                           QObject::tr("Could not save medium assignments. The assignments were rolled back."));
      return false;
    }
    return true;
  }

  void paint(ModelWidget *model) const
  {
    const bool show = enabled(colorsKey);
    QHash<QString, QColor> colors;
    for (auto line : model->getDiagramGraphicsView()->getConnectionsList()) {
      const int index = circuitOf.value(line->getStartElementName(), -1);
      QColor color;
      if (show && index >= 0 && circuitOf.value(line->getEndElementName(), -1) == index) {
        const auto &circuit = circuits.at(index);
        if (circuit.conflict) color = QColor("#ef5350");
        else if (!circuit.fluid.isEmpty()) {
          if (!colors.contains(circuit.fluid)) colors.insert(circuit.fluid, colorFor(circuit.fluid));
          color = colors.value(circuit.fluid);
        }
      }
      if (line->property("fluidLineColor").value<QColor>() != color) {
        line->setProperty("fluidLineColor", color);
        line->update();
      }
    }
  }

private:
  OMCProxy *omc;
  QString name;
  Bindings types, original, fixedMedia, selected, expected, resolvedNames;
  QSet<QString> arrays, dynamic, unsupported;
  QHash<QString, QString> known;
  QHash<QString, TypeInfo> info;
  QHash<QString, bool> connectors;
  QMap<QString, QStringList> edges, endpoints;
  QHash<QString, int> nodeCircuit;

  QString binding(const QString &node)
  {
    if (!assignments.contains(node)) {
      const auto modifier = omc->getElementModifierValue(name, node);
      const auto value = packageBinding(modifier, node.section('.', 1));
      if (modifier.contains("final ")) {
        fixed.insert(node);
        fixedMedia[node] = value;
      }
      if ((!modifier.isEmpty() && value.isEmpty()) || value.endsWith(".PartialMedium")) unsupported.insert(node);
      assignments.insert(node, value);
    }
    return assignments.value(node);
  }

  bool isFluidPort(const QString &type)
  {
    if (standardPort(type)) return true;
    if (connectors.contains(type)) return connectors.value(type);
    connectors.insert(type, false);
    if (!type.isEmpty() && omc->isWhat(StringHandler::Connector, type)) {
      for (const auto &base : omc->getInheritedClasses(type)) {
        if (isFluidPort(base)) return connectors[type] = true;
      }
    }
    return false;
  }

  TypeInfo typeInfo(const QString &type)
  {
    if (info.contains(type)) return info.value(type);
    info.insert(type, {});
    TypeInfo result;
    for (const auto &base : omc->getInheritedClasses(type)) {
      const auto inherited = typeInfo(base);
      if (inherited.ports.isEmpty()) continue;
      const auto overrides = omc->getExtendsModifierNames(type, base);
      for (auto it = inherited.ports.cbegin(); it != inherited.ports.cend(); ++it) {
        auto port = it.value();
        if (overrides.contains(port.package) || overrides.contains(it.key() + ".Medium")) port = {};
        result.ports.insert(it.key(), port);
      }
      if (!inherited.selector.isEmpty()) result.selector = inherited.selector;
      result.expected.insert(inherited.expected);
    }
    for (const auto &element : omc->getElements(type)) {
      if (!isFluidPort(element.getClassName())) continue;
      const auto port = element.getName();
      const auto package = packageBinding(omc->getElementModifierValue(type, port + ".Medium"), "Medium");
      if (!package.isEmpty() && !package.contains('.') && omc->isReplaceable(type + "." + package)) {
        result.ports[port] = {package, {}};
      } else if (package.startsWith("Modelica.Media.") && !package.endsWith(".PartialMedium")) {
        result.ports[port] = {port, package};
      } else {
        result.ports[port] = {};
      }
    }
    if (!result.ports.isEmpty()) {
      // Fixed packages may serve multiple independent ports on a shared-medium model.
      const auto ports = parseBindings(omc->getNamedAnnotation(type, "__OpenModelica_FluidPorts"));
      for (auto it = ports.cbegin(); it != ports.cend(); ++it) {
        if (result.ports.contains(it.key()) && it.value().contains('.')) {
          result.ports[it.key()] = {it.value().section('.', 0, 0), it.value().section('.', 1)};
        }
      }
      const auto selector = omc->getNamedAnnotation(type, "__OpenModelica_FluidSelector");
      if (!selector.isEmpty()) result.selector = selector;
      result.expected.insert(parseBindings(omc->getNamedAnnotation(type, "__OpenModelica_ExpectedFluids")));
    }
    info[type] = result;
    return result;
  }

  QString mediumOf(const QString &endpoint)
  {
    if (known.contains(endpoint)) return known.value(endpoint);
    static const QRegularExpression exposed(R"(^([A-Za-z_]\w*)(?:\[[\d, ]+\])?$)");
    const auto outer = exposed.match(endpoint);
    if (outer.hasMatch() && isFluidPort(types.value(outer.captured(1)))) {
      const auto port = typeInfo(name).ports.value(outer.captured(1));
      if (port.package.isEmpty()) return {};
      const auto node = name + "." + port.package;
      fixed.insert(node);
      fixedMedia[node] = port.fixed.isEmpty() ? port.package : port.fixed;
      endpoints[node].append(endpoint);
      known.insert(endpoint, node);
      return node;
    }
    // A subsystem exposes its port and public package. Never reach through to an internal component.
    static const QRegularExpression port(R"(^([A-Za-z_]\w*)(?:\[[\d, ]+\])?\.([A-Za-z_]\w*)(?:\[[\d, ]+\])?$)");
    const auto match = port.match(endpoint);
    if (!match.hasMatch()) return {};
    const auto instance = match.captured(1);
    const auto portName = match.captured(2);
    const auto type = types.value(instance);
    if (type.isEmpty()) return {};
    const auto data = typeInfo(type);
    if (!data.ports.contains(portName)) return {};
    const auto spec = data.ports.value(portName);
    if (spec.package.isEmpty() || !omc->getElementModifierValue(name, instance + "." + portName + ".Medium").isEmpty()) {
      warnings.append(QObject::tr("Cannot resolve the package of %1.").arg(endpoint));
      return {};
    }
    const auto node = instance + "." + spec.package;
    if (!spec.fixed.isEmpty()) {
      fixed.insert(node);
      fixedMedia[node] = spec.fixed;
    }
    if (!data.selector.isEmpty()) {
      const auto fields = data.selector.split('|');
      static const QRegularExpression identifier(R"(^[A-Za-z_]\w*$)");
      if (fields.size() == 3 && identifier.match(fields.at(0)).hasMatch() && identifier.match(fields.at(1)).hasMatch()) {
        const auto option = omc->getElementModifierValue(name, instance + "." + fields.at(0));
        const auto input = omc->getElementModifierValue(name, instance + "." + fields.at(1));
        const auto fluid = parseBindings(fields.at(2)).value(option);
        if (fluid.isEmpty() || (!input.isEmpty() && input != "false")) dynamic.insert(node);
        else selected[node] = fluid;
      }
    }
    if (data.expected.contains(portName)) expected[node] = data.expected.value(portName);
    known.insert(endpoint, node);
    endpoints[node].append(endpoint);
    return node;
  }

  void connectPorts(const QString &a, const QString &b)
  {
    const auto first = mediumOf(a);
    const auto second = mediumOf(b);
    if (first.isEmpty() || second.isEmpty()) {
      if (first.isEmpty() && second.isEmpty()) return;
      const auto recognized = first.isEmpty() ? second : first;
      unsupported.insert(recognized);
      edges[recognized];
      warnings.append(QObject::tr("Incomplete fluid path between %1 and %2.").arg(a, b));
    } else {
      edges[first].append(second);
      edges[second].append(first);
    }
  }

  QString canonical(const QString &package)
  {
    if (resolvedNames.contains(package)) return resolvedNames.value(package);
    QString value = package;
    if (types.contains(package) && omc->isPackage(name + "." + package)) {
      // Only unwrap a plain alias. Modified packages can have different property laws.
      static const QRegularExpression alias(R"(^\s*(?:replaceable\s+)?package\s+\w+\s*=\s*(\.?[\w.]+)\s*(?:constrainedby\s+[\w.]+\s*)?;\s*$)");
      const auto match = alias.match(omc->list(name + "." + package));
      if (match.hasMatch()) value = match.captured(1);
    }
    if (value.startsWith('.')) value.remove(0, 1);
    resolvedNames[package] = value;
    return value;
  }

  void resolve()
  {
    for (auto it = edges.cbegin(); it != edges.cend(); ++it) {
      if (nodeCircuit.contains(it.key())) continue;
      Circuit c;
      QStringList pending{it.key()};
      QSet<QString> media, fluids;
      bool incomplete = false;
      while (!pending.isEmpty()) {
        const auto node = pending.takeLast();
        if (nodeCircuit.contains(node)) continue;
        nodeCircuit.insert(node, circuits.size());
        c.nodes.append(node);
        c.endpoints.append(endpoints.value(node));
        pending.append(edges.value(node));
        const auto value = fixed.contains(node) ? fixedMedia.value(node) : binding(node);
        if (unsupported.contains(node)) incomplete = true;
        if (dynamic.contains(node)) c.dynamic = true;
        if (selected.contains(node)) fluids.insert(selected.value(node));
        if (value.isEmpty() || automatic.contains(node)) continue;
        if (c.medium.isEmpty()) c.medium = value;
        media.insert(canonical(value));
        c.sources.append(node + " = " + value + (selected.contains(node) ? " (" + selected.value(node) + ")" : QString()));
      }
      for (const auto &end : c.endpoints) circuitOf.insert(end, circuits.size());
      if (incomplete || media.size() > 1 || fluids.size() > 1) {
        c.conflict = true;
        c.warning = incomplete ? QObject::tr("Unsupported assignment or connection") : QObject::tr("Conflicting fluids");
      } else if (media.isEmpty()) {
        c.warning = QObject::tr("No source. Set a medium on one component.");
      } else {
        c.fluid = c.dynamic ? QString() : (fluids.isEmpty() ? *media.cbegin() : *fluids.cbegin());
        for (const auto &node : c.nodes) {
          if (!c.fluid.isEmpty() && expected.contains(node) && canonical(expected.value(node)) != c.fluid) {
            c.conflict = true;
            c.warning = QObject::tr("%1 expects %2, received %3").arg(node, expected.value(node), c.fluid);
          }
        }
        if (!c.conflict) {
          for (const auto &node : c.nodes) {
            if (!fixed.contains(node) && (assignments.value(node).isEmpty()
                || (automatic.contains(node) && assignments.value(node) != c.medium))) changes.insert(node, c.medium);
          }
        }
      }
      if (!c.warning.isEmpty()) warnings.append(c.warning + "\n" + (c.sources.isEmpty() ? c.nodes : c.sources).join(", "));
      circuits.append(c);
    }
  }
};

} // namespace

bool FluidMedia::isFluidLine(LineAnnotation *line)
{
  auto start = line->getStartElement();
  return start && (standardPort(start->getClassName()) || fluidConnector(start->getModel()));
}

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
  const QString name = item->getNameStructure();
  const QString title = QObject::tr("Propagate Fluid Media");
  FluidGraph graph(model);
  if (graph.changes.isEmpty()) {
    QString message = graph.warnings.join("\n\n");
    if (message.isEmpty()) {
      message = !graph.circuits.isEmpty() ? QObject::tr("All recognized circuits already have their media assigned.")
                               : QObject::tr("No supported fluid connections were found. Connect Modelica.Fluid ports with replaceable medium packages.");
    }
    QMessageBox::information(model, title, message);
    return;
  }

  QDialog dialog(model);
  dialog.setWindowTitle(title);
  auto layout = new QVBoxLayout(&dialog);
  auto label = new QLabel(QObject::tr("Fill missing media and update automatic assignments in %1. Explicit assignments will stay unchanged.").arg(name));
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
  for (auto it = graph.changes.cbegin(); it != graph.changes.cend(); ++it) {
    const auto component = it.key().section('.', 0, 0);
    const auto package = it.key().section('.', 1);
    auto row = new QTreeWidgetItem(table, {component, package, it.value()});
    for (int column = 0; column < 3; ++column) row->setToolTip(column, row->text(column));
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
  if (!graph.apply()) return;
  model->getUndoStack()->push(new OMCUndoCommand(item, before, model->createModelInfo(), title));
  model->updateModelText();
}

QString FluidMedia::automaticMedia(ModelWidget *model)
{
  return MainWindow::instance()->getOMCProxy()->getNamedAnnotation(model->getLibraryTreeItem()->getNameStructure(), autoTag);
}

void FluidMedia::refresh(ModelWidget *model)
{
  if (hasFluid(model) && !model->isElementMode()) FluidGraph(model).paint(model);
}

bool FluidMedia::allowConnection(ModelWidget *model, LineAnnotation *line)
{
  if (!isFluidLine(line)) return true;
  const FluidGraph graph(model, line);
  const int index = graph.circuitOf.value(line->getStartElementName(), -1);
  if (index < 0) {
    return QMessageBox::question(MainWindow::instance(), QObject::tr("Unresolved fluid connection"),
                                 QObject::tr("The medium cannot be checked for this connection. Keep it unresolved?"),
                                 QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) == QMessageBox::Yes;
  }
  if (!graph.circuits.at(index).conflict) return true;
  const auto &c = graph.circuits.at(index);
  QMessageBox box(QMessageBox::Warning, QObject::tr("Check fluid connection"),
                  c.warning + "\n\n" + line->getStartElementName() + "  ↔  " + line->getEndElementName()
                  + "\n\n" + c.sources.join("\n"), QMessageBox::Cancel, MainWindow::instance());
  box.setTextFormat(Qt::PlainText);
  auto keep = box.addButton(QObject::tr("Keep unresolved"), QMessageBox::AcceptRole);
  box.setDefaultButton(QMessageBox::Cancel);
  box.exec();
  return box.clickedButton() == keep;
}

bool FluidMedia::synchronize(ModelWidget *model, const QString &endpoint, const QString &copied)
{
  if (!model || model->isElementMode() || !model->getLibraryTreeItem()->isModelica()
      || model->getLibraryTreeItem()->isReadOnly() || model->getLibraryTreeItem()->isSystemLibrary()) return false;
  if (!hasFluid(model) && copied.isEmpty() && (!endpoint.isEmpty() || automaticMedia(model).isEmpty())) return false;
  FluidGraph graph(model, nullptr, copied);
  if (!enabled(enabledKey)) graph.changes.clear();
  const bool changed = graph.apply(endpoint);
  graph.paint(model);
  return changed;
}

void FluidMedia::inspect(ModelWidget *model)
{
  if (!model || !model->getLibraryTreeItem()->isModelica() || !model->getDiagramGraphicsView() || model->isElementMode()) {
    QMessageBox::information(MainWindow::instance(), QObject::tr("Fluid circuits"), QObject::tr("Open a Modelica diagram first."));
    return;
  }
  auto item = model->getLibraryTreeItem();
  if (!model->validateText(&item) || !item || item->getModelWidget() != model) return;
  FluidGraph graph(model);
  QDialog dialog(MainWindow::instance());
  dialog.setWindowTitle(QObject::tr("Fluid Circuits and Colors"));
  auto layout = new QVBoxLayout(&dialog);
  auto colors = new QCheckBox(QObject::tr("Color connections by fluid"), &dialog);
  colors->setChecked(enabled(colorsKey));
  auto live = new QCheckBox(QObject::tr("Automatically propagate media when editing connections and parameters"), &dialog);
  live->setChecked(enabled(enabledKey));
  layout->addWidget(colors);
  layout->addWidget(live);
  auto tree = new QTreeWidget;
  tree->setObjectName("FluidCircuitTree");
  tree->setHeaderLabels({QObject::tr("Circuit / component"), QObject::tr("Medium"), QObject::tr("Assignment"), QObject::tr("Color")});
  tree->header()->setStretchLastSection(false);
  tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
  tree->setColumnWidth(1, 225);
  tree->setColumnWidth(2, 145);
  tree->setColumnWidth(3, 110);
  tree->setStyleSheet("QTreeView::item { min-height: 26px; padding: 2px 3px; }");
  layout->addWidget(tree);
  auto status = new QLabel;
  status->setTextFormat(Qt::PlainText);
  status->setWordWrap(true);
  status->setTextInteractionFlags(Qt::TextSelectableByMouse);
  layout->addWidget(status);
  QMap<QString, QColor> palette;
  QMultiMap<QString, QPushButton*> chips;
  auto updateChip = [&](const QString &fluid, const QColor &color) {
    palette[fluid] = color;
    for (auto button : chips.values(fluid)) {
      button->setText(color.name().toUpper());
      button->setStyleSheet(QString("QPushButton { background: %1; color: %2; border-radius: 4px; padding: 0px; }")
                            .arg(color.name(), qGray(color.rgb()) > 135 ? "#101820" : "#ffffff"));
    }
  };
  QMap<QTreeWidgetItem*, QString> modes;
  for (int i = 0; i < graph.circuits.size(); ++i) {
    const auto &c = graph.circuits.at(i);
    auto row = new QTreeWidgetItem(tree);
    row->setData(0, Qt::UserRole, i);
    row->setText(0, QObject::tr("Circuit %1").arg(i + 1));
    row->setText(1, c.dynamic ? QObject::tr("Variable mixture") : c.fluid);
    row->setToolTip(1, c.fluid);
    row->setText(2, c.conflict ? QObject::tr("Conflict") : c.medium.isEmpty() ? QObject::tr("No source") : QObject::tr("Connected"));
    if (c.conflict) row->setForeground(2, QColor("#ef5350"));
    if (!c.fluid.isEmpty() && !c.conflict) {
      auto button = new QPushButton(tree);
      button->setAutoDefault(false);
      button->setToolTip(QObject::tr("Choose a color for %1 in all diagrams").arg(c.fluid));
      tree->setItemWidget(row, 3, button);
      chips.insert(c.fluid, button);
      updateChip(c.fluid, colorFor(c.fluid));
      QObject::connect(button, &QPushButton::clicked, &dialog, [&, fluid = c.fluid]() {
        auto color = QColorDialog::getColor(palette.value(fluid), &dialog, fluid, QColorDialog::DontUseNativeDialog);
        if (color.isValid()) updateChip(fluid, color);
      });
    }
    for (const auto &node : c.nodes) {
      const auto assignment = graph.assignments.value(node);
      const bool locked = graph.fixed.contains(node);
      auto child = new QTreeWidgetItem(row);
      child->setText(0, node);
      child->setToolTip(0, node);
      child->setText(1, locked && assignment.isEmpty() ? c.medium : assignment);
      if (locked) child->setText(2, QObject::tr("Fixed"));
      else if (assignment.isEmpty()) child->setText(2, QObject::tr("Unassigned"));
      else {
        child->setText(2, graph.automatic.contains(node) ? QObject::tr("Automatic") : QObject::tr("Explicit"));
        child->setToolTip(2, QObject::tr("Check to follow the circuit. Uncheck to keep this assignment."));
        child->setCheckState(2, graph.automatic.contains(node) ? Qt::Checked : Qt::Unchecked);
        if (!canEdit(model)) child->setFlags(child->flags() & ~Qt::ItemIsUserCheckable);
        modes[child] = node;
      }
    }
    row->setExpanded(true);
  }
  QObject::connect(tree, &QTreeWidget::itemChanged, &dialog, [tree](QTreeWidgetItem *row, int column) {
    if (column == 2 && row->parent()) {
      QSignalBlocker blocker(tree);
      row->setText(2, row->checkState(2) == Qt::Checked ? QObject::tr("Automatic") : QObject::tr("Explicit"));
    }
  });
  auto info = new QLabel(QObject::tr("Check an assignment to follow the circuit. A circuit needs at least one fixed or explicit medium. "
                                     "Red indicates a conflict. Variable mixtures keep their original wire colors."));
  info->setWordWrap(true);
  layout->addWidget(info);
  auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  auto locate = buttons->addButton(QObject::tr("Apply and highlight"), QDialogButtonBox::ActionRole);
  auto reset = buttons->addButton(QObject::tr("Reset colors"), QDialogButtonBox::ResetRole);
  layout->addWidget(buttons);
  auto currentIndex = [tree]() {
    auto row = tree->currentItem();
    if (!row) return -1;
    return (row->parent() ? row->parent() : row)->data(0, Qt::UserRole).toInt();
  };
  QObject::connect(tree, &QTreeWidget::currentItemChanged, &dialog, [&]() {
    const int i = currentIndex();
    if (i < 0) return;
    const auto &c = graph.circuits.at(i);
    const auto detail = c.warning.isEmpty() ? c.sources.join(", ") : c.warning;
    status->setText(detail.size() > 150 ? detail.left(147) + "…" : detail);
    status->setToolTip(detail);
  });
  locate->setEnabled(tree->topLevelItemCount() > 0);
  if (tree->topLevelItemCount()) tree->setCurrentItem(tree->topLevelItem(0));
  else status->setText(graph.warnings.isEmpty() ? QObject::tr("No supported fluid connections in this diagram.") : graph.warnings.join("\n"));
  QObject::connect(locate, &QPushButton::clicked, &dialog, [&]() {
    const int index = currentIndex();
    if (index < 0) return;
    auto view = model->getDiagramGraphicsView();
    view->scene()->clearSelection();
    for (auto line : view->getConnectionsList()) {
      if (graph.circuitOf.value(line->getStartElementName(), -1) == index) line->setSelected(true);
    }
    dialog.accept();
  });
  QObject::connect(reset, &QPushButton::clicked, &dialog, [&]() {
    for (const auto &fluid : palette.keys()) updateChip(fluid, defaultColor(fluid));
  });
  QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  dialog.resize(830, 565);
  if (!dialog.exec()) return;
  auto settings = Utilities::getApplicationSettings();
  settings->setValue(enabledKey, live->isChecked());
  settings->setValue(colorsKey, colors->isChecked());
  for (auto it = palette.cbegin(); it != palette.cend(); ++it) settings->setValue(colorKey(it.key()), it.value());
  const auto previous = graph.automatic;
  for (auto it = modes.cbegin(); it != modes.cend(); ++it) {
    if (it.key()->checkState(2) == Qt::Checked) graph.automatic.insert(it.value(), graph.assignments.value(it.value()));
    else graph.automatic.remove(it.value());
  }
  if (previous != graph.automatic && canEdit(model)) {
    const auto before = model->createModelInfo();
    graph.changes.clear();
    if (graph.apply()) {
      synchronize(model);
      model->getUndoStack()->push(new OMCUndoCommand(item, before, model->createModelInfo(), dialog.windowTitle()));
      model->updateModelText();
    }
  }
  for (auto sub : MainWindow::instance()->getModelWidgetContainer()->subWindowList()) {
    refresh(qobject_cast<ModelWidget*>(sub->widget()));
  }
}
