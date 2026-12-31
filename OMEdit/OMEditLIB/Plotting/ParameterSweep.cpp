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

#include "VariablesWidget.h"

#if QT_CONFIG(process)
#include "SweepMetric.h"
#include "Options/OptionsDialog.h"
#include "OMPlot.h"
#include "PlotCurve.h"
#include "Util/StringHandler.h"

#include <QComboBox>
#include <QCompleter>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QSet>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTimer>
#include <cmath>

using namespace OMPlot;

namespace {

class ParameterSweepDialog : public QDialog
{
  Q_OBJECT
public:
  ParameterSweepDialog(VariablesWidget *pVariables, PlotWindow *pPlotWindow)
    : QDialog(pPlotWindow), mpVariables(pVariables), mpPlotWindow(pPlotWindow)
  {
    setWindowTitle(tr("Parameter sweep"));
    setMinimumWidth(470);
    auto layout = new QFormLayout(this);
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    for (auto list : {&mModel, &mParameter, &mOutput}) {
      list->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
      list->setMinimumContentsLength(26);
    }
    layout->addRow(tr("Simulation"), &mModel);
    layout->addRow(tr("Parameter"), &mParameter);
    layout->addRow(tr("From"), &mStart);
    layout->addRow(tr("To"), &mStop);
    mCount.setRange(2, 1000);
    mCount.setValue(5);
    layout->addRow(tr("Runs"), &mCount);
    mOutput.setEditable(true);
    mOutput.setInsertPolicy(QComboBox::NoInsert);
    mOutput.lineEdit()->setClearButtonEnabled(true);
    mOutput.lineEdit()->setPlaceholderText(tr("Search outputs"));
    mOutput.completer()->setCompletionMode(QCompleter::PopupCompletion);
    mOutput.completer()->setFilterMode(Qt::MatchContains);
    mOutput.completer()->setCaseSensitivity(Qt::CaseInsensitive);
    layout->addRow(tr("Output"), &mOutput);
    mMetric.addItem(tr("Final value"), SweepMetric::Final);
    mMetric.addItem(tr("Minimum"), SweepMetric::Minimum);
    mMetric.addItem(tr("Maximum"), SweepMetric::Maximum);
    mMetric.addItem(tr("Time average"), SweepMetric::Average);
    mMetric.addItem(tr("Integral"), SweepMetric::Integral);
    mMetric.addItem(tr("Overshoot"), SweepMetric::Overshoot);
    mMetric.addItem(tr("Settling time"), SweepMetric::Settling);
    layout->addRow(tr("Metric"), &mMetric);
    mDefinition.setWordWrap(true);
    mDefinition.setTextFormat(Qt::PlainText);
    layout->addRow(&mDefinition);
    mpPreview = new QPushButton(tr("Preview result"));
    mpPreview->setToolTip(tr("Calculate the selected metric on the saved result without running a simulation."));
    mPreview.setTextFormat(Qt::PlainText);
    mPreview.setWordWrap(true);
    layout->addRow(mpPreview, &mPreview);
    mStatus.setWordWrap(true);
    mStatus.setTextFormat(Qt::PlainText);
    mStatus.setMinimumHeight(2 * mStatus.fontMetrics().lineSpacing());
    layout->addRow(&mStatus);
    mProgress.setValue(0);
    layout->addRow(&mProgress);
    auto buttons = new QDialogButtonBox(QDialogButtonBox::Cancel);
    mpRun = buttons->addButton(tr("Run sweep"), QDialogButtonBox::AcceptRole);
    layout->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, this, &ParameterSweepDialog::start);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(&mModel, &QComboBox::currentTextChanged, this, &ParameterSweepDialog::populate);
    connect(&mParameter, &QComboBox::currentTextChanged, this, &ParameterSweepDialog::setRange);
    connect(&mOutput, &QComboBox::currentTextChanged, this, &ParameterSweepDialog::describeMetric);
    connect(&mOutput, &QComboBox::currentIndexChanged, this, &ParameterSweepDialog::describeMetric);
    connect(&mMetric, &QComboBox::currentTextChanged, this, &ParameterSweepDialog::describeMetric);
    connect(mpPreview, &QPushButton::clicked, this, &ParameterSweepDialog::preview);

    mProcess.setProcessChannelMode(QProcess::MergedChannels);
    connect(&mProcess, &QProcess::readyRead, this, [this]() { mLog = (mLog + mProcess.readAll()).right(2000); });
    connect(&mProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
      if (error == QProcess::FailedToStart) fail(mProcess.errorString());
    });
    connect(&mProcess, qOverload<int, QProcess::ExitStatus>(&QProcess::finished), this, &ParameterSweepDialog::finishedRun);
    mTimeout.setSingleShot(true);
    connect(&mTimeout, &QTimer::timeout, this, [this]() {
      mTimedOut = true;
      mProcess.kill();
    });

    // The top-level result is inserted before its variable tree is populated.
    connect(mpVariables->getVariablesTreeModel(), &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex &parent) {
      if (!parent.isValid()) QTimer::singleShot(0, this, &ParameterSweepDialog::addSimulations);
    });
    addSimulations();
  }

  ~ParameterSweepDialog() override
  {
    mProcess.disconnect(this);
    if (mProcess.state() != QProcess::NotRunning) {
      mProcess.kill();
      mProcess.waitForFinished(3000);
    }
  }

private:
  static bool canSweep(const SimulationOptions &options)
  {
    return options.isValid() && !options.isInteractiveSimulation() && options.getTargetLanguage() != "wasm-jit";
  }

  VariablesTreeItem *root() const
  {
    return mpVariables->getVariablesTreeModel()->findVariablesTreeItemOneLevel(mModel.currentText());
  }

  void addSimulations()
  {
    if (!mModel.isEnabled()) return;
    const bool selectActive = mModel.count() == 0;
    auto model = mpVariables->getVariablesTreeModel();
    const QSignalBlocker blocker(mModel);
    QSet<QString> existing;
    for (int i = 0; i < mModel.count(); ++i) existing.insert(mModel.itemText(i));
    for (auto item : model->getRootVariablesTreeItem()->mChildren) {
      if (!item->getSimulationOptions().isInteractiveSimulation() && !existing.contains(item->getFileName())) {
        mModel.addItem(item->getFileName());
        if (selectActive && item == model->getActiveVariablesTreeItem()) mModel.setCurrentIndex(mModel.count() - 1);
      }
    }
    if (selectActive) populate();
  }

  void addOutput(const QString &name, const QString &unit)
  {
    mOutput.addItem(unit.isEmpty() ? name : QString("%1 (%2)").arg(name, unit), name);
    mOutput.setItemData(mOutput.count() - 1, unit, Qt::UserRole + 1);
  }

  bool selectOutput()
  {
    const auto text = mOutput.currentText().trimmed();
    int index = mOutput.findText(text);
    if (index < 0) index = mOutput.findData(text);
    if (index < 0) {
      mPreview.setText(tr("Choose a recorded output from the list."));
      return false;
    }
    mOutput.setCurrentIndex(index);
    return true;
  }

  void populate()
  {
    const QSignalBlocker blocker(mOutput);
    mParameter.clear();
    mOutput.clear();
    mStart.clear();
    mStop.clear();
    auto item = root();
    const bool native = item && canSweep(item->getSimulationOptions());
    QString errorMessage;
    if (item && !native) {
      // Imported result trees can contain untyped grouping nodes without recorded data.
      try {
        ResultFileReader saved(QDir(item->getFilePath()).filePath(item->getFileName()).toStdString());
        const auto time = saved.timeName();
        for (const auto &name : saved.variables()) {
          if (name == time || saved.isParameter(name) || saved.type(name) == "String") continue;
          addOutput(QString::fromStdString(name), QString::fromStdString(saved.unit(name)));
        }
      } catch (const std::exception &error) {
        errorMessage = QString::fromUtf8(error.what());
      }
    } else if (item) {
      auto pending = item->mChildren;
      while (!pending.isEmpty()) {
        auto child = pending.takeLast();
        pending += child->mChildren;
        if (!child->isReal() || child->isMainArray()) continue;
        const QString name = child->getPlotVariable();
        if (child->isParameter() && child->isEditable()) {
          const QString label = child->getUnit().isEmpty() ? name : QString("%1 (%2)").arg(name, child->getUnit());
          mParameter.addItem(label, name);
        } else if (!child->isParameter() && child->getExistInResultFile() && name != "time") {
          addOutput(name, child->getUnit());
        }
      }
    }
    mParameter.model()->sort(0);
    mOutput.model()->sort(0);
    mParameter.setCurrentIndex(0);
    mOutput.setCurrentIndex(0);
    for (QWidget *field : QList<QWidget*>{&mParameter, &mStart, &mStop, &mCount}) field->setEnabled(native);
    mpRun->setEnabled(native && mParameter.count() && mOutput.count());
    mpPreview->setEnabled(mOutput.count() > 0);
    describeMetric();
    if (!item) {
      mStatus.setText(tr("Load a result to preview a metric, or simulate a model locally to run a sweep."));
    } else if (!errorMessage.isEmpty()) {
      mStatus.setText(errorMessage);
    } else if (!mOutput.count()) {
      mStatus.setText(tr("This result has no recorded numeric outputs."));
    } else if (!native) {
      mStatus.setText(tr("Preview uses the saved result. To run a sweep, simulate this model locally with a native target."));
    } else if (!mpRun->isEnabled()) {
      mStatus.setText(tr("This result needs an editable Real parameter and a recorded Real variable."));
    } else {
      mStatus.setText(tr("Enter values in the indicated units. The plot shows one metric value per run."));
    }
  }

  SweepMetric::Kind metric() const
  {
    return static_cast<SweepMetric::Kind>(mMetric.currentData().toInt());
  }

  QString metricUnit() const
  {
    const QString unit = mOutput.currentData(Qt::UserRole + 1).toString();
    switch (metric()) {
      case SweepMetric::Settling: return "s";
      case SweepMetric::Overshoot: return "%";
      case SweepMetric::Integral:
        if (unit.isEmpty() || unit == "1") return "s";
        if (unit.endsWith("/s") && unit.count('/') == 1) return unit.chopped(2);
        return QString("(%1)·s").arg(unit);
      default: return unit;
    }
  }

  void describeMetric()
  {
    mPreview.clear();
    QString text;
    switch (metric()) {
      case SweepMetric::Final: text = tr("Value at the end of the run."); break;
      case SweepMetric::Minimum: text = tr("Smallest recorded value, including event samples."); break;
      case SweepMetric::Maximum: text = tr("Largest recorded value, including event samples."); break;
      case SweepMetric::Average: text = tr("Trapezoidal integral divided by the recorded duration."); break;
      case SweepMetric::Integral: text = tr("Area under the output over time, using trapezoids between samples."); break;
      case SweepMetric::Overshoot: text = tr("Peak beyond the final value in the direction of change, as a percentage of the total change. Requires different initial and final values."); break;
      case SweepMetric::Settling: text = tr("Elapsed time until all remaining samples stay within 2% of the initial-to-final change around the final value."); break;
    }
    if (mOutput.currentText() == mOutput.itemText(mOutput.currentIndex()) && !metricUnit().isEmpty()) {
      text += tr(" The unit is %1.").arg(metricUnit());
    }
    mDefinition.setText(text);
  }

  std::optional<double> measure(const ResultFileReader &result) const
  {
    const auto name = mOutput.currentData().toString().toStdString();
    if (metric() == SweepMetric::Final) {
      double value;
      if (result.rows() && result.valueAt(name, result.stopTime(), value) && std::isfinite(value)) return value;
      return std::nullopt;
    }
    const auto time = result.trajectory(result.timeName());
    const auto output = result.trajectory(name);
    if (time.second != output.second) return std::nullopt;
    return SweepMetric::evaluate(metric(), time.first, output.first, time.second);
  }

  QString unavailable() const
  {
    return tr("Cannot calculate %1 for %2. Check the recorded samples and the metric definition.")
        .arg(mMetric.currentText(), mOutput.currentText());
  }

  void preview()
  {
    if (!selectOutput()) return;
    auto item = root();
    if (!item) {
      mPreview.setText(tr("The result is no longer available."));
      return;
    }
    try {
      const auto path = QDir(item->getFilePath()).filePath(item->getFileName());
      const auto value = measure(ResultFileReader(path.toStdString()));
      mPreview.setText(value ? (QString::number(*value, 'g', 8) + " " + metricUnit()).trimmed() : unavailable());
    } catch (const std::exception &error) {
      mPreview.setText(QString::fromUtf8(error.what()));
    }
  }

  void setRange()
  {
    auto item = root();
    if (!item || mParameter.currentIndex() < 0) return;
    auto parameter = mpVariables->getVariablesTreeModel()->findVariablesTreeItem(
          item->getFileName() + "." + mParameter.currentData().toString(), item);
    if (parameter) {
      const double value = parameter->getValue(parameter->getDisplayUnit(), parameter->getUnit()).toDouble();
      mStart.setText(QString::number(value, 'g', 12));
      mStop.setText(QString::number(value == 0 ? 1 : value * 2, 'g', 12));
    }
  }

  void start()
  {
    if (!selectOutput()) return;
    auto item = root();
    if (!item || !canSweep(item->getSimulationOptions())) {
      mStatus.setText(tr("The simulation is no longer available. Simulate the model again."));
      return;
    }
    bool okStart, okStop;
    mFrom = mStart.text().toDouble(&okStart);
    mTo = mStop.text().toDouble(&okStop);
    if (!okStart || !okStop || !std::isfinite(mFrom) || !std::isfinite(mTo) || mFrom == mTo) {
      mStatus.setText(tr("Enter two different finite numbers."));
      return;
    }
    const auto options = item->getSimulationOptions();
    mProgram = QDir(options.getWorkingDirectory()).filePath(options.getOutputFileName());
#if defined(_WIN32)
    QString warning;
    auto environment = StringHandler::modelicaSimulationProcessEnvironment(mProgram + ".bat", &warning);
    environment.insert("PATH", QFileInfo(options.getFileName()).absolutePath() + ";" + environment.value("PATH"));
    mProcess.setProcessEnvironment(environment);
    mProgram += ".exe";
#endif
    if (!QFileInfo(mProgram).isExecutable()) {
      mStatus.setText(tr("No local simulation executable. Simulate this model again with a native target."));
      return;
    }
    if (!mDirectory.isValid()) {
      mStatus.setText(mDirectory.errorString());
      return;
    }
    mProcess.setWorkingDirectory(OptionsDialog::instance()->getGeneralSettingsPage()->getWorkingDirectory());
    mFlags = options.getSimulationFlags();
    mOverrides = mpVariables->simulationOverrides(item, &mFlags);
    for (int i = 0; i < mFlags.size();) {
      const QString flag = mFlags.at(i).section('=', 0, 0);
      if (flag == "-r" || flag == "-outputPath" || flag == "-outputFormat") {
        const bool separateValue = mFlags.takeAt(i) == flag;
        if (separateValue && i < mFlags.size()) mFlags.removeAt(i);
      } else {
        ++i;
      }
    }
    mFlags << "-outputFormat=mat" << "-outputPath=" + mDirectory.path()
           << "-overrideFile=" + mDirectory.filePath("parameters.txt");
    mPoints.clear();
    mProgress.setRange(0, mCount.value());
    for (QWidget *field : QList<QWidget*>{&mModel, &mParameter, &mOutput, &mMetric, &mStart, &mStop, &mCount, mpRun, mpPreview}) {
      field->setEnabled(false);
    }
    runNext();
  }

  void runNext()
  {
    const int index = mPoints.size();
    const double t = double(index) / (mCount.value() - 1);
    mValue = (1 - t) * mFrom + t * mTo;
    const QString name = mParameter.currentData().toString();
    mOverrides.insert(name, QString::number(mValue, 'g', 17));
    QFile file(mDirectory.filePath("parameters.txt"));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
      fail(file.errorString());
      return;
    }
    for (auto it = mOverrides.cbegin(); it != mOverrides.cend(); ++it) {
      const auto line = (it.key() + "=" + it.value() + "\n").toUtf8();
      if (file.write(line) != line.size()) {
        fail(file.errorString());
        return;
      }
    }
    file.close();
    mResult = mDirectory.filePath(QString("run%1.mat").arg(index));
    mStatus.setText(tr("Run %1 of %2 · %3 = %4").arg(index + 1).arg(mCount.value()).arg(name).arg(mValue));
    mProgress.setValue(index);
    mLog.clear();
    mTimedOut = false;
    mTimeout.start(600000);
    mProcess.start(mProgram, mFlags + QStringList{"-r=" + mResult});
  }

  void finishedRun(int code, QProcess::ExitStatus status)
  {
    mTimeout.stop();
    if (mTimedOut || code != 0 || status != QProcess::NormalExit) {
      fail(mTimedOut ? tr("The simulation timed out.") : QString::fromUtf8(mLog + mProcess.readAll()));
      return;
    }
    try {
      ResultFileReader result(mResult.toStdString());
      const auto value = measure(result);
      if (!value) {
        fail(unavailable());
        return;
      }
      mPoints.append(QPointF(mValue, *value));
    } catch (const std::exception &error) {
      fail(QString::fromUtf8(error.what()));
      return;
    }
    QFile::remove(mResult);
    if (mPoints.size() < mCount.value()) {
      runNext();
      return;
    }
    auto plot = mpPlotWindow->getPlot();
    QString output = tr("%1 of %2").arg(mMetric.currentText(), mOutput.currentData().toString());
    if (!metricUnit().isEmpty()) output += QString(" (%1)").arg(metricUnit());
    const QString title = tr("%1 · %2 vs %3").arg(mModel.currentText(), output, mParameter.currentText());
    auto curve = new PlotCurve(title, "", mParameter.currentText(), "", "", output, "", "", plot);
    for (const QPointF &point : mPoints) {
      curve->addXAxisValue(point.x());
      curve->addYAxisValue(point.y());
    }
    curve->setCustomTitle(title);
    curve->setTitleLocal();
    curve->setCurveWidth(qMax(1.5, curve->getCurveWidth()));
    plot->addPlotCurve(curve);
    curve->plotData();
    curve->attach(plot);
    mpPlotWindow->updatePlot();
    accept();
  }

  void fail(const QString &message)
  {
    mTimeout.stop();
    QMessageBox error(QMessageBox::Warning, windowTitle(), mStatus.text(), QMessageBox::Close, this);
    error.setTextFormat(Qt::PlainText);
    error.setInformativeText(tr("Could not complete the sweep."));
    error.setDetailedText(message);
    error.exec();
    reject();
  }

  VariablesWidget *mpVariables;
  PlotWindow *mpPlotWindow;
  QComboBox mModel, mParameter, mOutput, mMetric;
  QLineEdit mStart, mStop;
  QSpinBox mCount;
  QLabel mStatus, mDefinition, mPreview;
  QProgressBar mProgress;
  QPushButton *mpRun, *mpPreview;
  QTemporaryDir mDirectory;
  QProcess mProcess;
  QTimer mTimeout;
  QString mProgram, mResult;
  QByteArray mLog;
  QStringList mFlags;
  QMap<QString, QString> mOverrides;
  QVector<QPointF> mPoints;
  double mFrom, mTo, mValue;
  bool mTimedOut = false;
};

} // namespace

void VariablesWidget::showParameterSweep(PlotWindow *pPlotWindow)
{
  ParameterSweepDialog dialog(this, pPlotWindow);
  dialog.exec();
}

#include "ParameterSweep.moc"
#endif
