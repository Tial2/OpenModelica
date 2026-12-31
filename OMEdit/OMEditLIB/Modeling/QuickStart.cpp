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

#include "QuickStart.h"

#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPainter>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QShortcut>
#include <QStandardPaths>
#include <QSvgRenderer>
#include <QTextDocumentFragment>
#include <QToolButton>

namespace {

const QString resourcePath = ":/Resources/QuickStart/";

class Illustration : public QWidget
{
public:
  Illustration()
  {
    setFixedHeight(154);
    setObjectName("GuideIllustration");
  }

  void load(const QString &path, const QString &description)
  {
    setAccessibleName(description);
    setVisible(mSvg.load(path));
    update();
  }

protected:
  void paintEvent(QPaintEvent *) override
  {
    QPainter painter(this);
    auto bounds = mSvg.defaultSize().scaled(size(), Qt::KeepAspectRatio);
    mSvg.render(&painter, QRectF((width() - bounds.width()) / 2, (height() - bounds.height()) / 2, bounds.width(), bounds.height()));
  }

private:
  QSvgRenderer mSvg;
};

void saveExample(QWidget *parent, const QString &fileName)
{
  QFile source(resourcePath + fileName);
  if (!source.open(QIODevice::ReadOnly)) {
    QMessageBox::warning(parent, QObject::tr("Save example model"), source.errorString());
    return;
  }
#if defined(__EMSCRIPTEN__)
  QFileDialog::saveFileContent(source.readAll(), fileName);
#else
  const QDir documents(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
  const auto path = QFileDialog::getSaveFileName(parent, QObject::tr("Save example model"), documents.filePath(fileName),
                                                 QObject::tr("Modelica models (*.mo)"));
  if (path.isEmpty()) return;
  QSaveFile target(path);
  if (!target.open(QIODevice::WriteOnly) || target.write(source.readAll()) != source.size() || !target.commit()) {
    QMessageBox::warning(parent, QObject::tr("Save example model"), QObject::tr("Could not save %1.").arg(path));
  }
#endif
}

QString searchText(const QJsonObject &page)
{
  QStringList parts;
  for (const auto key : {"topic", "title", "summary", "alt", "example", "difference", "model", "keywords"}) {
    parts.append(page.value(key).toString());
  }
  for (const auto &step : page.value("steps").toArray()) {
    parts.append(step.toString());
  }
  return QTextDocumentFragment::fromHtml(parts.join(' ')).toPlainText();
}

class Guide : public QDialog
{
  Q_OBJECT
public:
  explicit Guide(QWidget *parent) : QDialog(parent)
  {
    setObjectName("OMEditQuickStart");
    setWindowTitle(tr("OMEdit Quick Start and New Features"));
    setWindowIcon(QIcon(":/Resources/icons/quickStart.svg"));
    setWindowFlags(windowFlags() | Qt::WindowMinMaxButtonsHint);
    resize(960, 650);

    auto layout = new QHBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(22);
    auto navigation = new QVBoxLayout;
    layout->addLayout(navigation);
    mSearch = new QLineEdit;
    mSearch->setObjectName("GuideSearch");
    mSearch->setClearButtonEnabled(true);
    mSearch->setPlaceholderText(tr("Search guide"));
    mSearch->setAccessibleName(tr("Search guide"));
    auto find = new QShortcut(QKeySequence::Find, this);
    connect(find, &QShortcut::activated, this, [this]() { mSearch->setFocus(); mSearch->selectAll(); });
    navigation->addWidget(mSearch);
    mTopics = new QListWidget;
    mTopics->setObjectName("GuideTopics");
    mTopics->setAccessibleName(tr("Topics"));
    mTopics->setFrameShape(QFrame::NoFrame);
    mTopics->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    mTopics->setIconSize(QSize(20, 20));
    mTopics->setStyleSheet("QListWidget { font-size: 13px; }"
                           "QListWidget::item { padding: 8px 6px; border-radius: 5px; }"
                           "QListWidget::item:hover { background: rgba(68,147,236,0.12); }"
                           "QListWidget::item:selected { background: rgba(68,147,236,0.27); color: palette(text); }");
    navigation->addWidget(mTopics, 1);
    auto searchHint = new QLabel(tr("%1 to search").arg(QKeySequence(QKeySequence::Find).toString(QKeySequence::NativeText)));
    navigation->addWidget(searchHint);

    auto content = new QVBoxLayout;
    layout->addLayout(content, 1);
    mScroll = new QScrollArea;
    mScroll->setWidgetResizable(true);
    mScroll->setFrameShape(QFrame::NoFrame);
    mScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    content->addWidget(mScroll, 1);
    auto page = new QWidget;
    page->setStyleSheet("QLabel { font-size: 14px; }");
    auto body = new QVBoxLayout(page);
    body->setContentsMargins(0, 0, 10, 4);
    body->setSpacing(12);
    mTitle = new QLabel;
    mTitle->setObjectName("GuideTitle");
    mTitle->setWordWrap(true);
    mTitle->setStyleSheet("font-size: 23px; font-weight: 600;");
    body->addWidget(mTitle);
    mSummary = paragraph();
    body->addWidget(mSummary);
    mPicture = new Illustration;
    body->addWidget(mPicture);
    mSteps = paragraph();
    body->addWidget(mSteps);
    auto panel = new QFrame;
    panel->setObjectName("GuideExample");
    panel->setStyleSheet("#GuideExample { background: rgba(68,147,236,0.10); border-radius: 8px; }");
    auto exampleLayout = new QVBoxLayout(panel);
    auto caption = new QHBoxLayout;
    caption->addWidget(new QLabel(tr("<b>Try it</b>")), 1);
    mCopy = new QToolButton;
    mCopy->setIcon(QIcon(":/Resources/icons/copy.svg"));
    mCopy->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    mCopy->setText(tr("Copy"));
    mCopy->setToolTip(tr("Copy the example text"));
    caption->addWidget(mCopy);
    exampleLayout->addLayout(caption);
    mExample = paragraph();
    exampleLayout->addWidget(mExample);
    body->addWidget(panel);
    mDifference = paragraph();
    body->addWidget(mDifference);
    body->addStretch();
    mScroll->setWidget(page);
    mEmpty = new QLabel(tr("No matching topics. Try “wire”, “pressure” or “sweep”."));
    mEmpty->setWordWrap(true);
    mEmpty->setAlignment(Qt::AlignCenter);
    content->addWidget(mEmpty, 1);

    auto buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    mSave = buttons->addButton(tr("Save example…"), QDialogButtonBox::ActionRole);
    mSave->setObjectName("GuideSaveExample");
    for (auto button : buttons->buttons()) {
      if (auto push = qobject_cast<QPushButton*>(button)) push->setAutoDefault(false);
    }
    content->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(mSave, &QPushButton::clicked, this, [this]() { saveExample(this, topic().value("model").toString()); });
    connect(mCopy, &QToolButton::clicked, this, [this]() {
      QApplication::clipboard()->setText(topic().value("copy").toString());
      mCopy->setText(tr("Copied"));
    });

    QFile source(resourcePath + "guide.json");
    if (source.open(QIODevice::ReadOnly)) mPages = QJsonDocument::fromJson(source.readAll()).array();
    int width = 206;
    for (const auto &entry : mPages) {
      auto data = entry.toObject();
      const auto label = data.value("topic").toString();
      auto row = new QListWidgetItem(QIcon(":/Resources/icons/" + data.value("icon").toString() + ".svg"), label, mTopics);
      row->setData(Qt::UserRole, searchText(data));
      width = qMax(width, mTopics->fontMetrics().horizontalAdvance(label) + 60);
    }
    mTopics->setFixedWidth(width);
    connect(mTopics, &QListWidget::currentRowChanged, this, [this]() { showTopic(); });
    connect(mSearch, &QLineEdit::textChanged, this, [this](const QString &text) {
      int first = -1;
      const auto terms = text.simplified().split(' ', Qt::SkipEmptyParts);
      for (int i = 0; i < mTopics->count(); ++i) {
        auto row = mTopics->item(i);
        const auto contents = row->data(Qt::UserRole).toString();
        bool matches = true;
        for (const auto &term : terms) {
          if (!contents.contains(term, Qt::CaseInsensitive)) {
            matches = false;
            break;
          }
        }
        row->setHidden(!matches);
        if (matches && first < 0) first = i;
      }
      if (!mTopics->currentItem() || mTopics->currentItem()->isHidden()) {
        mTopics->setCurrentRow(first);
      }
    });
    connect(mSearch, &QLineEdit::returnPressed, mTopics, [this]() { mTopics->setFocus(); });
    if (mTopics->count()) mTopics->setCurrentRow(0);
    else showTopic();
    mTopics->setFocus();
  }

private:
  QJsonArray mPages;
  QLineEdit *mSearch;
  QListWidget *mTopics;
  QScrollArea *mScroll;
  QLabel *mTitle, *mSummary, *mSteps, *mExample, *mDifference, *mEmpty;
  Illustration *mPicture;
  QToolButton *mCopy;
  QPushButton *mSave;

  static QLabel *paragraph()
  {
    auto label = new QLabel;
    label->setTextFormat(Qt::RichText);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    auto policy = label->sizePolicy();
    policy.setHorizontalPolicy(QSizePolicy::Ignored);
    label->setSizePolicy(policy);
    return label;
  }

  QJsonObject topic() const
  {
    return mPages.at(mTopics->currentRow()).toObject();
  }

  void showTopic()
  {
    const bool found = mTopics->currentItem() && !mTopics->currentItem()->isHidden();
    mScroll->setVisible(found);
    mEmpty->setVisible(!found);
    mSave->setVisible(found && topic().contains("model"));
    if (!found) return;
    const auto data = topic();
    mTitle->setText(data.value("title").toString());
    mSummary->setText(data.value("summary").toString());
    mPicture->load(resourcePath + data.value("image").toString(), data.value("alt").toString());
    QString steps;
    int index = 0;
    for (const auto &step : data.value("steps").toArray()) {
      steps += QString("<p style='margin: 0 0 7px 0'><b>%1.</b> &nbsp;%2</p>").arg(++index).arg(step.toString());
    }
    mSteps->setText(steps);
    mExample->setText(data.value("example").toString());
    mCopy->setVisible(data.contains("copy"));
    mCopy->setText(tr("Copy"));
    mDifference->setText(tr("<b>In this build</b> &nbsp;") + data.value("difference").toString());
    mSave->setToolTip(data.value("model").toString());
    mScroll->ensureVisible(0, 0);
  }
};

} // namespace

void QuickStart::open(QWidget *parent)
{
  auto guide = parent->findChild<QDialog*>("OMEditQuickStart", Qt::FindDirectChildrenOnly);
  if (!guide) guide = new Guide(parent);
  if (guide->isMinimized()) guide->showNormal();
  guide->show();
  guide->raise();
  guide->activateWindow();
}

#include "QuickStart.moc"
