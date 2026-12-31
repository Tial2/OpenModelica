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

#include "RunComparison.h"
#include "MainWindow.h"
#include "PlotWindowContainer.h"
#include "VariablesWidget.h"
#include "OMC/OMCProxy.h"
#include "Util/Utilities.h"
#include "OMPlot.h"
#include "PlotCurve.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLocale>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>

namespace {

QString filePath(const QString &path)
{
  return path.isEmpty() ? QString() : QFileInfo(path).canonicalFilePath();
}

QString parameter(const omc::ResultFile &result, const std::string &name)
{
  if (!result.hasVariable(name) || !result.isParameter(name)) return {};
  if (result.type(name) == "String") {
    std::string text;
    if (result.stringAt(name, result.startTime(), text)) return '"' + QString::fromStdString(text) + '"';
  } else {
    double value;
    if (result.valueAt(name, result.startTime(), value)) {
      const auto unit = QString::fromStdString(result.unit(name));
      return (QString::number(value, 'g', QLocale::FloatingPointShortest) + " " + unit).trimmed();
    }
  }
  return RunComparisonDialog::tr("Unavailable");
}

QTreeWidget* table(const QStringList &headers, QWidget *parent)
{
  auto tree = new QTreeWidget(parent);
  tree->setHeaderLabels(headers);
  tree->setRootIsDecorated(false);
  tree->setUniformRowHeights(true);
  tree->header()->setStretchLastSection(false);
  tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
  for (int i = 1; i < headers.size(); ++i) tree->setColumnWidth(i, 155);
  return tree;
}

} // namespace

RunComparisonDialog::RunComparisonDialog(QWidget *parent)
  : QDialog(parent)
{
  setWindowTitle(tr("Compare runs"));
  setObjectName("RunComparisonDialog");
  resize(790, 590);
  auto layout = new QVBoxLayout(this);
  auto grid = new QGridLayout;
  grid->setColumnStretch(1, 1);
  layout->addLayout(grid);
  for (int i = 0; i < 2; ++i) {
    auto &run = mRuns[i];
    run.choice = new QComboBox;
    run.choice->setObjectName(i == 0 ? "ReferenceRun" : "ComparisonRun");
    run.choice->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    run.choice->setMinimumContentsLength(20);
    auto open = new QPushButton(tr("Open…"));
    run.save = new QPushButton(tr("Save run as…"));
    open->setAutoDefault(false);
    run.save->setAutoDefault(false);
    run.save->setToolTip(tr("Save a named copy before running the model again."));
    grid->addWidget(new QLabel(i == 0 ? tr("A · Reference") : tr("B · Comparison")), i, 0);
    grid->addWidget(run.choice, i, 1);
    grid->addWidget(open, i, 2);
    grid->addWidget(run.save, i, 3);
    connect(open, &QPushButton::clicked, this, [this, i]() { chooseFile(i, false); });
    connect(run.save, &QPushButton::clicked, this, [this, i]() { chooseFile(i, true); });
    connect(run.choice, &QComboBox::currentIndexChanged, this, &RunComparisonDialog::reload);
  }

  mpSearch = new QLineEdit;
  mpSearch->setPlaceholderText(tr("Search signals and parameters"));
  mpSearch->setClearButtonEnabled(true);
  layout->addWidget(mpSearch);
  mpTabs = new QTabWidget;
  mpSignals = table({tr("Signal"), tr("Recorded unit")}, mpTabs);
  mpSignals->setObjectName("RunSignals");
  mpTabs->addTab(mpSignals, tr("Signals"));
  auto page = new QWidget;
  auto column = new QVBoxLayout(page);
  mpChangesOnly = new QCheckBox(tr("Show differences only"));
  mpChangesOnly->setChecked(true);
  column->addWidget(mpChangesOnly);
  mpParameters = table({tr("Parameter"), tr("A · Reference"), tr("B · Comparison")}, page);
  mpParameters->setObjectName("RunParameters");
  column->addWidget(mpParameters);
  mpTabs->addTab(page, tr("Parameters"));
  layout->addWidget(mpTabs, 1);
  mpStatus = new QLabel;
  mpStatus->setTextFormat(Qt::PlainText);
  mpStatus->setWordWrap(true);
  layout->addWidget(mpStatus);
  auto buttons = new QDialogButtonBox(QDialogButtonBox::Close);
  mpPlot = buttons->addButton(tr("Overlay signals"), QDialogButtonBox::ActionRole);
  mpPlot->setDefault(true);
  layout->addWidget(buttons);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  connect(mpPlot, &QPushButton::clicked, this, &RunComparisonDialog::plot);
  connect(mpSearch, &QLineEdit::textChanged, this, &RunComparisonDialog::filter);
  connect(mpChangesOnly, &QCheckBox::toggled, this, &RunComparisonDialog::filter);
  connect(mpTabs, &QTabWidget::currentChanged, this, &RunComparisonDialog::filter);
  connect(mpSignals, &QTreeWidget::itemChanged, this, [this](QTreeWidgetItem *item) {
    if (item->checkState(0) == Qt::Checked) mChecked.insert(item->text(0));
    else mChecked.remove(item->text(0));
    updateButton();
  });
}

void RunComparisonDialog::compareRuns()
{
  mpSearch->clear();
  mpTabs->setCurrentIndex(0);
  populate(mRuns[0].choice->currentData().toString(), mRuns[1].choice->currentData().toString());
  exec();
  for (auto &run : mRuns) run.result.close();
}

void RunComparisonDialog::populate(const QString &first, const QString &second)
{
  auto model = MainWindow::instance()->getVariablesWidget()->getVariablesTreeModel();
  QStringList paths;
  for (auto item : model->getRootVariablesTreeItem()->mChildren) {
    const auto path = filePath(QDir(item->getFilePath()).filePath(item->getFileName()));
    if (path.isEmpty() || !QFileInfo(path).isFile()) continue;
    if (item == model->getActiveVariablesTreeItem()) paths.prepend(path);
    else paths.append(path);
  }
  for (const auto &path : mOpenedFiles) {
    if (QFileInfo(path).isFile()) paths.append(path);
  }
  paths.removeDuplicates();
  QHash<QString, int> nameCounts;
  for (const auto &path : paths) ++nameCounts[QFileInfo(path).fileName()];
  for (auto &run : mRuns) {
    const QSignalBlocker blocker(run.choice);
    run.choice->clear();
    run.choice->addItem(tr("Choose a result file"));
    for (const auto &path : paths) {
      const QFileInfo file(path);
      QString title = file.fileName();
      if (nameCounts.value(title) > 1) title += " — " + QDir::toNativeSeparators(file.absolutePath());
      run.choice->addItem(title, path);
      run.choice->setItemData(run.choice->count()-1, QDir::toNativeSeparators(path), Qt::ToolTipRole);
    }
    const bool reference = &run == &mRuns[0];
    QString selected = reference ? first : second;
    if (!paths.contains(selected)) {
      selected.clear();
      for (const auto &path : paths) {
        if (reference || path != mRuns[0].choice->currentData().toString()) {
          selected = path;
          break;
        }
      }
    }
    run.choice->setCurrentIndex(paths.indexOf(selected) + 1);
  }
  reload();
}

void RunComparisonDialog::chooseFile(int side, bool save)
{
  const auto current = mRuns[side].choice->currentData().toString();
  const auto other = mRuns[1-side].choice->currentData().toString();
  QString path;
  if (save) {
    const QFileInfo original(current);
    const auto suffix = "." + original.suffix();
    path = QFileDialog::getSaveFileName(this, tr("Save run as"), original.dir().filePath(original.completeBaseName() + "-copy" + suffix),
                                        tr("Result files (*%1)").arg(suffix), nullptr, QFileDialog::DontConfirmOverwrite);
    if (path.isEmpty()) return;
    if (!path.endsWith(suffix, Qt::CaseInsensitive)) path += suffix;
    QFile source(current);
    if (!source.copy(path)) {
      QMessageBox::warning(this, windowTitle(), QFileInfo::exists(path) ? tr("This file already exists. Choose a new name.") : source.errorString());
      return;
    }
  } else {
    path = QFileDialog::getOpenFileName(this, tr("Open run"), QFileInfo(other).absolutePath(),
                                        tr("Result files (*.mat *.csv *.plt *.arrow);;All files (*)"));
    if (path.isEmpty()) return;
  }
  path = filePath(path);
  mOpenedFiles.removeAll(path);
  mOpenedFiles.prepend(path);
  populate(side == 0 ? path : other, side == 1 ? path : other);
}

void RunComparisonDialog::updateButton()
{
  mpPlot->setEnabled(!mChecked.isEmpty());
  mpPlot->setText(mChecked.isEmpty() ? tr("Overlay signals") : tr("Overlay signals (%1)").arg(mChecked.size()));
}

void RunComparisonDialog::reload()
{
  const QSignalBlocker blocker(mpSignals);
  mpSignals->clear();
  mpParameters->clear();
  mChecked.clear();
  updateButton();
  mpTabs->setTabText(0, tr("Signals"));
  mpTabs->setTabText(1, tr("Parameters"));
  for (auto &run : mRuns) {
    run.result.close();
    run.save->setEnabled(false);
    run.choice->setToolTip(QDir::toNativeSeparators(run.choice->currentData().toString()));
  }
  try {
    for (auto &run : mRuns) {
      const auto path = run.choice->currentData().toString();
      if (path.isEmpty()) continue;
      run.result.open(path.toStdString());
      run.save->setEnabled(true);
    }
    const auto &a = mRuns[0].result;
    const auto &b = mRuns[1].result;
    if (!a.isOpen() || !b.isOpen() || mRuns[0].choice->currentData() == mRuns[1].choice->currentData()) {
      mpStatus->setText(tr("Choose two different files. Save a named copy of run A before you simulate again."));
      return;
    }
    QSet<QString> parameters;
    for (const auto &run : mRuns) {
      for (const auto &name : run.result.variables()) {
        if (run.result.isParameter(name)) parameters.insert(QString::fromStdString(name));
      }
    }
    int changed = 0;
    for (const auto &name : parameters) {
      auto left = parameter(a, name.toStdString());
      auto right = parameter(b, name.toStdString());
      const bool different = left != right;
      auto row = new QTreeWidgetItem(mpParameters, {name, left.isEmpty() ? tr("Missing") : left, right.isEmpty() ? tr("Missing") : right});
      row->setData(0, Qt::UserRole, different);
      for (int i = 0; i < 3; ++i) row->setToolTip(i, row->text(i));
      if (different) {
        ++changed;
        auto font = mpParameters->font();
        font.setBold(true);
        row->setFont(2, font);
        auto color = palette().color(QPalette::Highlight);
        color.setAlpha(70);
        row->setBackground(2, color);
      }
    }
    const auto time = a.timeName();
    const auto otherTime = b.timeName();
    for (const auto &name : a.variables()) {
      if (name == time || name == otherTime || !b.hasVariable(name) || a.isParameter(name) || b.isParameter(name)
          || a.type(name) == "String" || b.type(name) == "String" || a.unit(name) != b.unit(name)) continue;
      const auto key = QString::fromStdString(name);
      auto row = new QTreeWidgetItem(mpSignals, {key, QString::fromStdString(a.unit(name))});
      row->setToolTip(0, key);
      row->setCheckState(0, Qt::Unchecked);
    }
    mpSignals->sortItems(0, Qt::AscendingOrder);
    mpParameters->sortItems(0, Qt::AscendingOrder);
    mpTabs->setTabText(0, tr("Signals (%1)").arg(mpSignals->topLevelItemCount()));
    mpTabs->setTabText(1, tr("Parameters (%1 changed)").arg(changed));
    filter();
  } catch (const std::exception &error) {
    mpStatus->setText(QString::fromUtf8(error.what()));
  }
}

void RunComparisonDialog::filter()
{
  auto tree = mpTabs->currentIndex() == 0 ? mpSignals : mpParameters;
  const auto needle = mpSearch->text().trimmed();
  int visible = 0;
  for (int i = 0; i < tree->topLevelItemCount(); ++i) {
    auto item = tree->topLevelItem(i);
    const bool hide = !item->text(0).contains(needle, Qt::CaseInsensitive)
        || (tree == mpParameters && mpChangesOnly->isChecked() && !item->data(0, Qt::UserRole).toBool());
    item->setHidden(hide);
    if (!hide) ++visible;
  }
  if (!mRuns[0].result.isOpen() || !mRuns[1].result.isOpen()
      || mRuns[0].choice->currentData() == mRuns[1].choice->currentData()) return;
  if (!visible && !needle.isEmpty()) mpStatus->setText(tr("No matches. Clear the search to see other entries."));
  else if (tree == mpSignals) mpStatus->setText(visible
      ? tr("Check signals to overlay. A is solid and B is dashed. Each recorded unit gets its own plot.")
      : tr("No shared numeric signals with matching units."));
  else if (!tree->topLevelItemCount()) mpStatus->setText(tr("These files contain no recorded parameter information."));
  else mpStatus->setText(visible ? tr("Highlighted values differ from A. Missing means the parameter was not recorded in that run.")
                                 : tr("All recorded parameters match."));
}

void RunComparisonDialog::plot()
{
  if (mChecked.isEmpty()) return;
  auto main = MainWindow::instance();
  auto container = main->getPlotWindowContainer();
  const auto unit = main->getVariablesWidget()->getSimulationTimeComboBox()->currentText();
  const auto conversion = main->getOMCProxy()->convertUnits("s", unit);
  if (!conversion.unitsCompatible) {
    mpStatus->setText(tr("Choose a valid time unit in Results."));
    return;
  }
  QMap<QString, QStringList> groups;
  for (int i = 0; i < mpSignals->topLevelItemCount(); ++i) {
    const auto row = mpSignals->topLevelItem(i);
    if (mChecked.contains(row->text(0))) groups[row->text(1)].append(row->text(0));
  }
  QwtArray<double> times[2];
  for (int side = 0; side < 2; ++side) {
    const auto &result = mRuns[side].result;
    const auto time = result.trajectory(result.timeName());
    if (!time.second) {
      mpStatus->setText(tr("The result has no recorded time samples."));
      return;
    }
    times[side].reserve(time.second);
    for (size_t j = 0; j < time.second; ++j) {
      times[side].append(Utilities::convertUnit(time.first[j], conversion.offset, conversion.scaleFactor));
    }
    for (const auto &name : mChecked) {
      const auto values = result.trajectory(name.toStdString());
      if (values.second != time.second || !std::any_of(values.first, values.first + values.second, [](double x) { return std::isfinite(x); })) {
        mpStatus->setText(tr("Cannot overlay %1. Check that both runs contain numeric samples.").arg(name));
        return;
      }
    }
  }

  for (auto group = groups.cbegin(); group != groups.cend(); ++group) {
    auto window = container->addPlotWindow();
    if (!window) return;
    window->setWindowTitle(container->getUniqueName(group.key().isEmpty() ? tr("Comparison ") : tr("Comparison (%1) ").arg(group.key())));
    window->setPrefixUnits(false);
    window->setCanHavePrefixUnits(false);
    window->setAutoScale(true);
    window->setYCustomLabel(group.key());
    auto chart = window->getPlot();
    for (const auto &name : group.value()) {
      for (int side = 0; side < 2; ++side) {
        const auto &run = mRuns[side];
        const auto values = run.result.trajectory(name.toStdString());
        const auto file = QFileInfo(run.choice->currentData().toString()).fileName();
        const auto label = QString("%1 · %2 · %3").arg(side ? "B" : "A", file, name);
        auto curve = new OMPlot::PlotCurve(label, "", "time", "s", unit, name, group.key(), group.key(), chart);
        curve->mXAxisVector = times[side];
        curve->mYAxisVector.reserve(values.second);
        for (size_t j = 0; j < values.second; ++j) curve->addYAxisValue(values.first[j]);
        curve->setCustomTitle(label.toHtmlEscaped());
        curve->setTitleLocal();
        curve->setCurveStyle(side ? 2 : 1);
        curve->setCurveWidth(2);
        chart->addPlotCurve(curve);
        curve->plotData();
        curve->attach(chart);
      }
    }
    window->updatePlot();
  }
  accept();
}
