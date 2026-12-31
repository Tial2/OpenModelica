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

#include "DiagramPlayback.h"
#include "Annotations/LineAnnotation.h"
#include "Element/Element.h"
#include "MainWindow.h"
#include "Modeling/FluidMedia.h"
#include "Modeling/ModelWidgetContainer.h"
#include "Plotting/VariablesWidget.h"

#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <limits>

static QString reading(double value, const QString &unit)
{
  if (!std::isfinite(value)) return DiagramPlayback::tr("N/A");
  if (unit == "Pa") return QString::number(value / 1e5, 'g', 5) + " bar";
  return QString::number(value, 'g', 5) + (unit.isEmpty() ? QString() : " " + unit);
}

DiagramPlayback::DiagramPlayback(GraphicsView *view, const QList<LineAnnotation*> &connections)
  : QToolBar(view), mpView(view), mpVariables(MainWindow::instance()->getVariablesWidget())
{
  QHash<QString, int> degree;
  for (auto line : connections) {
    ++degree[line->getStartElementName()];
    ++degree[line->getEndElementName()];
  }
  for (auto line : connections) {
    if (!FluidMedia::isFluidLine(line)) continue;
    const auto a = line->getStartElementName();
    const auto b = line->getEndElementName();
    mWires.append(Wire{line, a, b, degree.value(a), degree.value(b)});
  }

  setObjectName("DiagramPlayback");
  setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  setIconSize(QSize(16, 16));
  mpArrows = addAction(QIcon(":/Resources/icons/fluidCircuits.svg"), tr("Flow arrows"));
  mpArrows->setObjectName("FlowArrows");
  mpArrows->setCheckable(true);
  mpArrows->setChecked(true);
  mpArrows->setVisible(!mWires.isEmpty());
  mpArrows->setToolTip(tr("Show recorded flow direction. Faster arrows mean greater mass flow."));
  auto add = addAction(QIcon(":/Resources/icons/plot-window.svg"), tr("Add probe…"));
  add->setObjectName("AddMeasurementProbe");
  add->setToolTip(tr("Pin a result, or right-click a component or wire to narrow the list"));
  mpClear = addAction(QIcon(":/Resources/icons/delete.svg"), tr("Clear probes"));
  mpClear->setVisible(false);
  connect(add, &QAction::triggered, this, [this]() { showPicker(mpView->viewport()->rect().center(), {}); });
  connect(mpArrows, &QAction::toggled, this, [this]() { mpView->viewport()->update(); });
  connect(mpClear, &QAction::triggered, this, [this]() {
    mProbes.clear();
    mDrag = -1;
    mpClear->setVisible(false);
    mpView->viewport()->update();
  });
  connect(view, &GraphicsView::updateDynamicSelect, this, &DiagramPlayback::advance);
  connect(view, &GraphicsView::resetDynamicSelect, this, &DiagramPlayback::reset);
  view->viewport()->installEventFilter(this);
  hide();
}

bool DiagramPlayback::hasResult() const
{
  return mReady && mpVariables && mRevision == mpVariables->playbackRevision()
         && mpVariables->playbackResult().isOpen();
}

void DiagramPlayback::reset()
{
  mReady = false;
  mDrag = -1;
  hide();
  mpView->viewport()->update();
}

double DiagramPlayback::connectionFlow(double start, double end, int startDegree, int endDegree)
{
  // At a junction the port flow is the sum of all branches. Only a leaf measures this wire.
  const bool a = startDegree == 1 && std::isfinite(start);
  const bool b = endDegree == 1 && std::isfinite(end);
  if (a && b && std::abs(start + end) > 1e-8 + 1e-5*std::max(std::abs(start), std::abs(end))) return 0;
  const double rate = a ? -start : b ? end : 0;
  return std::abs(rate) > 1e-10 ? rate : 0;
}

void DiagramPlayback::advance(double time)
{
  if (!mpVariables || !mpVariables->playbackResult().isOpen()) {
    reset();
    return;
  }
  const bool restart = !hasResult() || time < mTime;
  if (mRevision != mpVariables->playbackRevision()) {
    mRevision = mpVariables->playbackRevision();
    mProbes.clear();
    mDrag = -1;
    mpClear->setVisible(false);
  }
  const double dt = restart ? 0 : time - mTime;
  mTime = time;
  mReady = true;
  if (isHidden()) show();
  auto read = [this](const QString &port, int degree) {
    if (degree != 1) return std::numeric_limits<double>::quiet_NaN();
    const auto value = mpVariables->readVariableValue(port + ".m_flow", mTime, false);
    if (!value.second) return std::numeric_limits<double>::quiet_NaN();
    // Public connectors face out of the model, opposite to component ports.
    return port.contains('.') ? value.first : -value.first;
  };
  for (auto &wire : mWires) {
    const double rate = connectionFlow(read(wire.start, wire.startDegree), read(wire.end, wire.endDegree),
                                       wire.startDegree, wire.endDegree);
    // Bound the visual speed to keep large flows from appearing to run backwards.
    const double speed = 120 * std::atan(rate * 2);
    wire.phase = restart ? 0 : std::fmod(wire.phase + speed * dt, 64.0);
    wire.rate = rate;
  }
}

void DiagramPlayback::drawFlow(QPainter *painter, const Wire &wire) const
{
  const auto line = wire.line.data();
  if (!line || !line->isVisible() || line->scene() != mpView->scene() || !wire.rate) return;
  const auto path = line->deviceTransform(mpView->viewportTransform()).map(line->getShape());
  const double length = path.length();
  if (length < 15 || !std::isfinite(length)) return;
  auto color = line->property("fluidLineColor").value<QColor>();
  if (!color.isValid()) color = palette().color(QPalette::Highlight);
  const int count = int(std::clamp(length / 64, 1.0, 512.0));
  const double step = (length - 12)/count;
  const double phase = wire.phase/64 + 0.5;
  const double first = 6 + (phase - std::floor(phase))*step;
  painter->setPen(QPen(palette().color(QPalette::Base), 1.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
  painter->setBrush(color);
  const QPolygonF arrow{QPointF(6,0), QPointF(-5,-5), QPointF(-3,0), QPointF(-5,5)};
  for (int i = 0; i < count; ++i) {
    const double fraction = path.percentAtLength(first + i*step);
    const auto point = path.pointAtPercent(fraction);
    if (!mpView->viewport()->rect().adjusted(-8,-8,8,8).contains(point.toPoint())) continue;
    painter->save();
    painter->translate(point);
    painter->rotate(-path.angleAtPercent(fraction) + (wire.rate < 0 ? 180 : 0));
    painter->drawPolygon(arrow);
    painter->restore();
  }
}

void DiagramPlayback::drawProbe(QPainter *painter, Probe &probe)
{
  const auto sample = mpVariables->readVariableValue(probe.name, mTime, false);
  const auto value = sample.second ? reading(sample.first, probe.unit) : tr("N/A");
  const QPoint anchor = mpView->mapFromScene(probe.anchor);
  const auto bounds = mpView->viewport()->rect();
  probe.hit = {};
  if (!bounds.contains(anchor)) return;
  const auto metrics = painter->fontMetrics();
  const int width = qMin(bounds.width(), qMax(metrics.horizontalAdvance(probe.name), metrics.horizontalAdvance(value)) + 22);
  const int height = 2*metrics.height() + 14;
  QPoint pos = anchor + probe.offset;
  pos.setX(qBound(0, pos.x(), qMax(0,bounds.width()-width)));
  pos.setY(qBound(0, pos.y(), qMax(0,bounds.height()-height)));
  probe.hit = QRect(pos, QSize(width,height));
  const auto accent = palette().color(QPalette::Highlight);
  painter->setPen(QPen(accent, 1.5));
  painter->setBrush(accent);
  painter->drawLine(anchor, probe.hit.center());
  painter->drawEllipse(anchor, 3, 3);
  painter->setBrush(palette().color(QPalette::Base));
  painter->drawRoundedRect(probe.hit, 6, 6);
  painter->setPen(palette().color(QPalette::Text));
  painter->drawText(pos + QPoint(10, 5 + metrics.ascent()), metrics.elidedText(probe.name, Qt::ElideMiddle, width-20));
  auto font = painter->font();
  font.setBold(true);
  painter->setFont(font);
  painter->drawText(pos + QPoint(10, 8 + metrics.height() + metrics.ascent()), value);
}

void DiagramPlayback::draw(QPainter *painter)
{
  if (!hasResult()) return;
  painter->save();
  if (mpArrows->isChecked()) {
    for (const auto &wire : mWires) drawFlow(painter, wire);
  }
  for (auto &probe : mProbes) {
    painter->save();
    drawProbe(painter, probe);
    painter->restore();
  }
  painter->restore();
}

void DiagramPlayback::removeProbe(int index)
{
  mProbes.removeAt(index);
  mDrag = -1;
  mpClear->setVisible(!mProbes.isEmpty());
  mpView->viewport()->update();
}

bool DiagramPlayback::eventFilter(QObject *watched, QEvent *event)
{
  if (watched != mpView->viewport() || !hasResult()) return QToolBar::eventFilter(watched, event);
  if (event->type() == QEvent::MouseButtonPress) {
    auto mouse = static_cast<QMouseEvent*>(event);
    if (mouse->button() != Qt::LeftButton) return false;
    for (int i = mProbes.size()-1; i >= 0; --i) {
      if (mProbes.at(i).hit.contains(mouse->pos())) {
        mDrag = i;
        mPrevious = mouse->pos();
        return true;
      }
    }
  } else if (mDrag >= 0 && event->type() == QEvent::MouseMove) {
    auto mouse = static_cast<QMouseEvent*>(event);
    mProbes[mDrag].offset += mouse->pos() - mPrevious;
    mPrevious = mouse->pos();
    mpView->viewport()->update();
    return true;
  } else if (mDrag >= 0 && event->type() == QEvent::MouseButtonRelease) {
    mDrag = -1;
    return true;
  }
  return QToolBar::eventFilter(watched, event);
}

void DiagramPlayback::chooseProbe(const QPoint &position, Element *element)
{
  if (!hasResult()) return;
  QStringList targets;
  for (int i = mProbes.size()-1; i >= 0; --i) {
    if (mProbes.at(i).hit.contains(position)) {
      QMenu menu(this);
      auto remove = menu.addAction(tr("Remove probe"));
      if (menu.exec(mpView->viewport()->mapToGlobal(position)) == remove && i < mProbes.size()) removeProbe(i);
      return;
    }
  }
  if (element) {
    targets << element->getName();
  } else {
    for (auto item : mpView->items(QRect(position-QPoint(4,4), QSize(9,9)))) {
      auto line = dynamic_cast<LineAnnotation*>(item);
      if (line && line->isConnection()) {
        targets << line->getStartElementName() << line->getEndElementName();
        break;
      }
    }
  }
  showPicker(position, targets);
}

void DiagramPlayback::showPicker(const QPoint &position, const QStringList &targets)
{
  if (!hasResult()) return;
  const auto &result = mpVariables->playbackResult();
  const auto revision = mRevision;
  QStringList candidates, parameters;
  for (const auto &name : result.variables()) {
    const QString key = QString::fromStdString(name);
    bool match = targets.isEmpty();
    for (const auto &prefix : targets) {
      if (key == prefix || key.startsWith(prefix + '.') || key.startsWith(prefix + '[')) match = true;
    }
    if (match && result.type(name) != "String") {
      (result.isParameter(name) ? parameters : candidates).append(key);
    }
  }
  std::sort(candidates.begin(), candidates.end(), [](const QString &a, const QString &b) {
    const int left = a.count('.');
    const int right = b.count('.');
    return left == right ? a < b : left < right;
  });
  parameters.sort();
  candidates.append(parameters);

  QDialog dialog(this);
  dialog.setObjectName("MeasurementProbeDialog");
  dialog.setWindowTitle(tr("Add measurement probe"));
  dialog.resize(510, 420);
  auto layout = new QVBoxLayout(&dialog);
  auto title = new QLabel(targets.isEmpty() ? tr("Recorded variables") : targets.join("  ↔  "));
  title->setWordWrap(true);
  title->setTextFormat(Qt::PlainText);
  layout->addWidget(title);
  auto filter = new QLineEdit;
  filter->setObjectName("ProbeSearch");
  filter->setClearButtonEnabled(true);
  filter->setPlaceholderText(tr("Search variables"));
  layout->addWidget(filter);
  auto list = new QTreeWidget;
  list->setObjectName("ProbeVariables");
  list->setColumnCount(2);
  list->setHeaderLabels({tr("Variable"), tr("Current value")});
  list->setRootIsDecorated(false);
  list->header()->setStretchLastSection(false);
  list->header()->setSectionResizeMode(0, QHeaderView::Stretch);
  list->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
  layout->addWidget(list, 1);
  auto hint = new QLabel;
  layout->addWidget(hint);
  auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  auto pin = buttons->button(QDialogButtonBox::Ok);
  pin->setText(tr("Pin probe"));
  layout->addWidget(buttons);
  auto populate = [&]() {
    list->clear();
    if (!hasResult() || mRevision != revision) {
      dialog.reject();
      return;
    }
    const auto needle = filter->text().trimmed();
    int matches = 0;
    for (const auto &name : candidates) {
      if (!name.contains(needle, Qt::CaseInsensitive)) continue;
      if (matches == 200) break;
      double value = 0;
      if (!result.valueAt(name.toStdString(), mTime, value) || !std::isfinite(value)) continue;
      const auto unit = QString::fromStdString(result.unit(name.toStdString()));
      auto item = new QTreeWidgetItem(list, {name, reading(value, unit)});
      item->setToolTip(0, name);
      item->setData(0, Qt::UserRole, unit);
      ++matches;
    }
    pin->setEnabled(matches > 0);
    if (matches) list->setCurrentItem(list->topLevelItem(0));
    hint->setText(!matches ? tr("No recorded numeric values found.") :
                  matches == 200 ? tr("Showing the first 200. Refine your search.") :
                  tr("Drag a probe to move it. Right-click it to remove it."));
  };
  connect(filter, &QLineEdit::textChanged, &dialog, populate);
  connect(list, &QTreeWidget::itemDoubleClicked, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  populate();
  filter->setFocus();
  if (dialog.exec() != QDialog::Accepted || !list->currentItem() || !hasResult() || mRevision != revision) return;
  const auto item = list->currentItem();
  const QString unit = item->data(0, Qt::UserRole).toString();
  auto anchor = mpView->mapToScene(position);
  if (targets.isEmpty()) {
    const auto name = item->text(0).section('.', 0, 0).section('[', 0, 0);
    if (auto component = mpView->getElementObject(name)) {
      const auto center = component->sceneBoundingRect().center();
      if (mpView->viewport()->rect().contains(mpView->mapFromScene(center))) anchor = center;
    }
  }
  int offset = -52;
  for (const auto &probe : mProbes) {
    if (QLineF(mpView->mapFromScene(probe.anchor), mpView->mapFromScene(anchor)).length() < 30) {
      offset += probe.hit.height() + 6;
    }
  }
  mProbes.append(Probe{item->text(0), unit, anchor, QPoint(22,offset), {}});
  mpClear->setVisible(true);
  mpView->viewport()->update();
}
