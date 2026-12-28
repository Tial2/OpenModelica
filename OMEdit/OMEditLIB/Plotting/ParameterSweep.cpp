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
#include "Options/OptionsDialog.h"
#include "OMPlot.h"
#include "PlotCurve.h"
#include "Util/StringHandler.h"

#include <QComboBox>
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
public:
  ParameterSweepDialog(VariablesWidget *pVariables, PlotWindow *pPlotWindow)
    : QDialog(pPlotWindow), mpVariables(pVariables), mpPlotWindow(pPlotWindow)
  {
    setWindowTitle(tr("Parameter sweep"));
    setMinimumWidth(420);
    auto layout = new QFormLayout(this);
    layout->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    layout->addRow(tr("Simulation"), &mModel);
    layout->addRow(tr("Parameter"), &mParameter);
    layout->addRow(tr("From"), &mStart);
    layout->addRow(tr("To"), &mStop);
    mCount.setRange(2, 1000);
    mCount.setValue(5);
    layout->addRow(tr("Runs"), &mCount);
    layout->addRow(tr("Final value of"), &mOutput);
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
      if (canSweep(item->getSimulationOptions()) && !existing.contains(item->getFileName())) {
        mModel.addItem(item->getFileName());
        if (selectActive && item == model->getActiveVariablesTreeItem()) mModel.setCurrentIndex(mModel.count() - 1);
      }
    }
    if (selectActive) populate();
  }

  void populate()
  {
    mParameter.clear();
    mOutput.clear();
    mStart.clear();
    mStop.clear();
    auto item = root();
    if (item) {
      auto pending = item->mChildren;
      while (!pending.isEmpty()) {
        auto child = pending.takeLast();
        pending += child->mChildren;
        if (!child->isReal() || child->isMainArray()) continue;
        const QString name = child->getPlotVariable();
        const QString label = child->getUnit().isEmpty() ? name : QString("%1 (%2)").arg(name, child->getUnit());
        if (child->isParameter() && child->isEditable()) {
          mParameter.addItem(label, name);
        } else if (!child->isParameter() && child->getExistInResultFile() && name != "time") {
          mOutput.addItem(label, name);
        }
      }
    }
    mParameter.model()->sort(0);
    mOutput.model()->sort(0);
    mParameter.setCurrentIndex(0);
    mOutput.setCurrentIndex(0);
    mpRun->setEnabled(mParameter.count() && mOutput.count());
    if (!item) {
      mStatus.setText(tr("Simulate a model locally first. Imported result files cannot be re-simulated."));
    } else if (!mpRun->isEnabled()) {
      mStatus.setText(tr("This result needs an editable Real parameter and a recorded Real variable."));
    } else {
      mStatus.setText(tr("Enter values in the indicated units. The plot shows the final output of each run."));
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
    for (QWidget *field : QList<QWidget*>{&mModel, &mParameter, &mOutput, &mStart, &mStop, &mCount, mpRun}) field->setEnabled(false);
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
      double value;
      if (!result.rows() || !result.valueAt(mOutput.currentData().toString().toStdString(), result.stopTime(), value)
          || !std::isfinite(value)) {
        fail(tr("The result has no finite final value for %1.").arg(mOutput.currentText()));
        return;
      }
      mPoints.append(QPointF(mValue, value));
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
    const QString title = tr("%1 · %2 vs %3").arg(mModel.currentText(), mOutput.currentText(), mParameter.currentText());
    auto curve = new PlotCurve(title, "", mParameter.currentText(), "", "", tr("Final %1").arg(mOutput.currentText()), "", "", plot);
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
  QComboBox mModel, mParameter, mOutput;
  QLineEdit mStart, mStop;
  QSpinBox mCount;
  QLabel mStatus;
  QProgressBar mProgress;
  QPushButton *mpRun;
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
#endif
