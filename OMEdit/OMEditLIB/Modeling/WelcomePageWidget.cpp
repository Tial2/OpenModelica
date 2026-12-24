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

#include "Modeling/WelcomePageWidget.h"
#include "MainWindow.h"
#include "Options/OptionsDialog.h"
#include "Util/Helper.h"
#include "LibraryTreeWidget.h"
#include "Util/NetworkAccessManager.h"
#include "Util/ResourceCache.h"
#include "Util/Utilities.h"

#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QLocale>
#include <QMenu>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSettings>
#include <QSplitter>
#include <QStyleOptionButton>
#include <QStylePainter>
#include <QTimer>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QXmlStreamReader>

namespace {
const int maximumContentWidth = 1120;
const int maximumNewsWidth = 300;
const int minimumNewsWidth = 240;
const int narrowPageWidth = 720;

/*!
 * \brief createTextLabel
 * Creates a label that lets the mouse through to the widget below it.
 * \param text
 * \param role - the text style used by the global style sheet.
 * \param elideMode
 * \return
 */
Label* createTextLabel(const QString &text, const QString &role, Qt::TextElideMode elideMode = Qt::ElideNone)
{
  Label *pLabel = new Label(text);
  pLabel->setProperty("role", role);
  pLabel->setTextInteractionFlags(Qt::NoTextInteraction);
  pLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
  pLabel->setElideMode(elideMode);
  // the size hint depends on the font of the style sheet
  pLabel->ensurePolished();
  return pLabel;
}

/*!
 * \brief createActionCard
 * Creates a large button with an icon, a title and a short description.
 * \param icon
 * \param title
 * \param description
 * \return
 */
QPushButton* createActionCard(const QIcon &icon, const QString &title, const QString &description)
{
  QPushButton *pButton = new QPushButton;
  pButton->setObjectName("WelcomeActionCard");
  pButton->setAccessibleName(title);
  pButton->setAccessibleDescription(description);
  pButton->setToolTip(description);
  pButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
  QLabel *pIconLabel = new QLabel;
  pIconLabel->setPixmap(icon.pixmap(QSize(24, 24)));
  pIconLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
  QVBoxLayout *pLayout = new QVBoxLayout(pButton);
  pLayout->setContentsMargins(16, 12, 16, 12);
  pLayout->setSpacing(4);
  pLayout->addWidget(pIconLabel);
  pLayout->addWidget(createTextLabel(title, "section", Qt::ElideRight));
  pLayout->addWidget(createTextLabel(description, "caption", Qt::ElideRight));
  pButton->setMinimumHeight(pLayout->sizeHint().height());
  return pButton;
}

/*!
 * \brief createExampleCard
 * Creates a large button with a drawing above a title and a short description.
 * \param drawing
 * \param title
 * \param description
 * \return
 */
QPushButton* createExampleCard(const QString &drawing, const QString &title, const QString &description)
{
  QPushButton *pButton = createActionCard(QIcon(), title, description);
  QLabel *pDrawingLabel = pButton->findChild<QLabel*>(QString(), Qt::FindDirectChildrenOnly);
  pDrawingLabel->setPixmap(QIcon(drawing).pixmap(QSize(176, 72), pButton->devicePixelRatioF()));
  pDrawingLabel->setAlignment(Qt::AlignCenter);
  pButton->layout()->setSpacing(6);
  pButton->setMinimumHeight(pButton->layout()->sizeHint().height());
  return pButton;
}

/*!
 * \brief createListWidget
 * Creates a list that is as high as its items. The page scrolls instead of the list.
 * \param objectName
 * \return
 */
QListWidget* createListWidget(const QString &objectName)
{
  QListWidget *pListWidget = new QListWidget;
  pListWidget->setObjectName(objectName);
  pListWidget->setFrameStyle(QFrame::NoFrame);
  pListWidget->setViewMode(QListView::ListMode);
  pListWidget->setMovement(QListView::Static);
  pListWidget->setSelectionMode(QAbstractItemView::NoSelection);
  pListWidget->setFocusPolicy(Qt::NoFocus);
  pListWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  return pListWidget;
}

/*!
 * \brief fitListHeight
 * Makes the list as high as its items and hides it when it is empty.
 * \param pListWidget
 */
void fitListHeight(QListWidget *pListWidget)
{
  int height = 2 * pListWidget->frameWidth() + 4;
  for (int i = 0; i < pListWidget->count(); ++i) {
    height += pListWidget->item(i)->sizeHint().height();
  }
  pListWidget->setFixedHeight(height);
  pListWidget->setVisible(pListWidget->count() > 0);
}

/*!
 * \brief The ElidedButton class
 * A left aligned text button that shortens its text to the available width.
 */
class ElidedButton : public QPushButton
{
protected:
  virtual void paintEvent(QPaintEvent *event) override
  {
    Q_UNUSED(event);
    QStylePainter painter(this);
    QStyleOptionButton option;
    initStyleOption(&option);
    const int textWidth = style()->subElementRect(QStyle::SE_PushButtonContents, &option, this).width();
    option.text = fontMetrics().elidedText(option.text, Qt::ElideRight, textWidth, Qt::TextShowMnemonic);
    painter.drawControl(QStyle::CE_PushButton, option);
  }
};

/*!
 * \brief addListRow
 * Shows the item as a button with a muted second line.
 * \param pListWidget
 * \param pItem
 * \param title
 * \param details
 * \param toolTip
 * \param pTrailingWidget - optional widget at the end of the row.
 * \return the button that opens the item.
 */
QPushButton* addListRow(QListWidget *pListWidget, QListWidgetItem *pItem, const QString &title, const QString &details, const QString &toolTip,
                        QWidget *pTrailingWidget = nullptr)
{
  QWidget *pRowWidget = new QWidget(pListWidget);
  pRowWidget->setToolTip(toolTip);
  QPushButton *pOpenButton = new ElidedButton;
  pOpenButton->setObjectName("RecentFileOpenButton");
  // a single & is a mnemonic
  pOpenButton->setText(QString(title).replace("&", "&&"));
  pOpenButton->setToolTip(toolTip);
  pOpenButton->setFlat(true);
  pOpenButton->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
  Label *pDetailsLabel = createTextLabel(details, "caption", Qt::ElideMiddle);
  pDetailsLabel->setToolTip(toolTip);
  QHBoxLayout *pDetailsLayout = new QHBoxLayout;
  pDetailsLayout->setContentsMargins(4, 0, 0, 0);
  pDetailsLayout->addWidget(pDetailsLabel);
  QVBoxLayout *pTextLayout = new QVBoxLayout;
  pTextLayout->setContentsMargins(0, 0, 0, 0);
  pTextLayout->setSpacing(0);
  pTextLayout->addWidget(pOpenButton);
  pTextLayout->addLayout(pDetailsLayout);
  QHBoxLayout *pRowLayout = new QHBoxLayout(pRowWidget);
  pRowLayout->setContentsMargins(0, 4, 0, 4);
  pRowLayout->setSpacing(4);
  pRowLayout->addLayout(pTextLayout, 1);
  if (pTrailingWidget) {
    pRowLayout->addWidget(pTrailingWidget, 0, Qt::AlignVCenter);
  }
  pListWidget->setItemWidget(pItem, pRowWidget);
  pItem->setSizeHint(QSize(0, pRowWidget->sizeHint().height()));
  return pOpenButton;
}

/*!
 * \brief createPanel
 * Creates a panel with a heading row, a text for the empty state and a list.
 * \param heading
 * \param pHeadingButton
 * \param pEmptyLabel
 * \param pListWidget
 * \return
 */
QFrame* createPanel(const QString &heading, QPushButton *pHeadingButton, Label *pEmptyLabel, QListWidget *pListWidget)
{
  QFrame *pFrame = new QFrame;
  pHeadingButton->setProperty("kind", "quiet");
  pEmptyLabel->setProperty("role", "caption");
  pEmptyLabel->setWordWrap(true);
  QHBoxLayout *pHeadingLayout = new QHBoxLayout;
  pHeadingLayout->setContentsMargins(0, 0, 0, 0);
  pHeadingLayout->addWidget(createTextLabel(heading, "section", Qt::ElideRight), 1);
  pHeadingLayout->addWidget(pHeadingButton, 0, Qt::AlignRight);
  QVBoxLayout *pLayout = new QVBoxLayout(pFrame);
  pLayout->setContentsMargins(16, 12, 16, 12);
  pLayout->setSpacing(8);
  pLayout->addLayout(pHeadingLayout);
  pLayout->addWidget(pEmptyLabel);
  pLayout->addWidget(pListWidget);
  pLayout->addStretch(1);
  return pFrame;
}
}

/*!
 * \class WelcomePageWidget
 * \brief The start page with the common actions, the recent models and files and the latest news.
 */
/*!
 * \brief WelcomePageWidget::WelcomePageWidget
 * \param pParent
 */
WelcomePageWidget::WelcomePageWidget(QWidget *pParent)
  : QWidget(pParent)
{
  // header
  QLabel *pPixmapLabel = new QLabel;
  pPixmapLabel->setPixmap(QPixmap(":/Resources/icons/modeling.png").scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation));
  QVBoxLayout *pHeadingLayout = new QVBoxLayout;
  pHeadingLayout->setSpacing(4);
  pHeadingLayout->addWidget(createTextLabel(Helper::applicationName, "title"));
  pHeadingLayout->addWidget(createTextLabel(tr("Build, simulate and explore Modelica models."), "caption", Qt::ElideRight));
  QHBoxLayout *pHeaderLayout = new QHBoxLayout;
  pHeaderLayout->setSpacing(16);
  pHeaderLayout->addWidget(pPixmapLabel);
  pHeaderLayout->addLayout(pHeadingLayout, 1);
  // action cards
  QPushButton *pCreateModelButton = createActionCard(ResourceCache::getIcon(":/Resources/icons/new.svg"), tr("New model"), tr("Start with an empty model"));
  connect(pCreateModelButton, &QPushButton::clicked, MainWindow::instance(), &MainWindow::createNewModelicaClass);
  QPushButton *pOpenModelButton = createActionCard(ResourceCache::getIcon(":/Resources/icons/open.svg"), tr("Open file"), tr("Open a model or library"));
  connect(pOpenModelButton, &QPushButton::clicked, MainWindow::instance(), &MainWindow::openModelicaFile);
  QPushButton *pSystemLibrariesButton = createActionCard(ResourceCache::getIcon(":/Resources/icons/libraries.svg"), tr("Browse libraries"),
                                                         tr("Load system libraries and their examples"));
  pSystemLibrariesButton->setMenu(MainWindow::instance()->getLibrariesMenu());
  QPushButton *pInstallLibraryButton = createActionCard(ResourceCache::getIcon(":/Resources/icons/add-icon.svg"), tr("Install library"),
                                                        tr("Get more Modelica libraries"));
  connect(pInstallLibraryButton, &QPushButton::clicked, MainWindow::instance(), &MainWindow::openInstallLibraryDialog);
  mActionCards << pCreateModelButton << pOpenModelButton << pSystemLibrariesButton << pInstallLibraryButton;
  mpActionsLayout = new QGridLayout;
  mpActionsLayout->setSpacing(12);
  // examples
  struct Example {QString mDrawing, mTitle, mDescription, mNameStructure;};
  const QList<Example> examples = {
    {":/Resources/icons/example-circuit.svg", tr("Chaotic circuit"), tr("Electrical"), "Modelica.Electrical.Analog.Examples.ChuaCircuit"},
    {":/Resources/icons/example-control.svg", tr("Speed control"), tr("Signals and PI controller"), "Modelica.Blocks.Examples.PID_Controller"},
    {":/Resources/icons/example-pendulum.svg", tr("Double pendulum"), tr("3D mechanics"), "Modelica.Mechanics.MultiBody.Examples.Elementary.DoublePendulum"},
    {":/Resources/icons/example-motor.svg", tr("DC motor"), tr("Electrical machine"), "Modelica.Electrical.Machines.Examples.DCMachines.DCPM_Start"}
  };
  foreach (const Example &example, examples) {
    QPushButton *pExampleButton = createExampleCard(example.mDrawing, example.mTitle, example.mDescription);
    connect(pExampleButton, &QPushButton::clicked, this, [this, nameStructure = example.mNameStructure]() {openExample(nameStructure);});
    mExampleCards.append(pExampleButton);
  }
  mpExamplesLayout = new QGridLayout;
  mpExamplesLayout->setSpacing(12);
  // recent models
  mpNoRecentModelLabel = new Label(tr("Models you open appear here."));
  mpRecentModelItemsListWidget = createListWidget("RecentModelItemsList");
  connect(mpRecentModelItemsListWidget, &QListWidget::itemClicked, this, &WelcomePageWidget::openRecentModelItem);
  mpClearRecentModelsButton = new QPushButton(tr("Clear"));
  mpClearRecentModelsButton->setToolTip(Helper::clearRecentModels);
  connect(mpClearRecentModelsButton, &QPushButton::clicked, MainWindow::instance(), &MainWindow::clearRecentModelsList);
  QFrame *pRecentModelsFrame = createPanel(tr("Recent models"), mpClearRecentModelsButton, mpNoRecentModelLabel, mpRecentModelItemsListWidget);
  pRecentModelsFrame->setProperty("role", "card");
  // recent files
  mpNoRecentFileLabel = new Label(tr("Files you open appear here."));
  mpRecentItemsListWidget = createListWidget("RecentItemsList");
  connect(mpRecentItemsListWidget, &QListWidget::itemClicked, this, &WelcomePageWidget::openRecentFileItem);
  mpClearRecentFilesButton = new QPushButton(tr("Clear"));
  mpClearRecentFilesButton->setToolTip(Helper::clearRecentFiles);
  connect(mpClearRecentFilesButton, &QPushButton::clicked, MainWindow::instance(), &MainWindow::clearRecentFilesList);
  QFrame *pRecentFilesFrame = createPanel(tr("Recent files"), mpClearRecentFilesButton, mpNoRecentFileLabel, mpRecentItemsListWidget);
  pRecentFilesFrame->setProperty("role", "card");
  // latest news
  mpNoLatestNewsLabel = new Label;
  mpLatestNewsListWidget = createListWidget("LatestNewsList");
  mpLatestNewsListWidget->hide();
  connect(mpLatestNewsListWidget, &QListWidget::itemClicked, this, &WelcomePageWidget::openLatestNewsItem);
  QPushButton *pReloadLatestNewsButton = new QPushButton(Helper::reload);
  connect(pReloadLatestNewsButton, &QPushButton::clicked, this, &WelcomePageWidget::addLatestNewsListItems);
  mpLatestNewsFrame = createPanel(tr("News"), pReloadLatestNewsButton, mpNoLatestNewsLabel, mpLatestNewsListWidget);
  Label *pVisitWebsiteLabel = new Label("<a href=\"https://www.openmodelica.org\">www.openmodelica.org</a>");
  pVisitWebsiteLabel->setToolTip(tr("Open the OpenModelica website"));
  pVisitWebsiteLabel->setTextFormat(Qt::RichText);
  pVisitWebsiteLabel->setTextInteractionFlags(Qt::TextBrowserInteraction);
  pVisitWebsiteLabel->setOpenExternalLinks(true);
  // above the stretch at the end of the panel
  QVBoxLayout *pLatestNewsLayout = static_cast<QVBoxLayout*>(mpLatestNewsFrame->layout());
  pLatestNewsLayout->insertWidget(pLatestNewsLayout->count() - 1, pVisitWebsiteLabel);
  /* Read the show latest news settings */
  if (!OptionsDialog::instance()->getGeneralSettingsPage()->getShowLatestNewsCheckBox()->isChecked()) {
    mpLatestNewsFrame->setVisible(false);
  }
  // create http object for request
  mpLatestNewsNetworkAccessManager = new NetworkAccessManager;
  connect(mpLatestNewsNetworkAccessManager, &QNetworkAccessManager::finished, this, &WelcomePageWidget::readLatestNewsXML);
  addLatestNewsListItems();
  // splitters
  mpRecentSplitter = new QSplitter;
  mpRecentSplitter->addWidget(pRecentModelsFrame);
  mpRecentSplitter->addWidget(pRecentFilesFrame);
  mpSplitter = new QSplitter;
  mpSplitter->addWidget(mpRecentSplitter);
  mpSplitter->addWidget(mpLatestNewsFrame);
  mpSplitter->setStretchFactor(0, 1);
  mpSplitter->setStretchFactor(1, 0);
  // Read the welcome page splitters state
  QSettings *pSettings = Utilities::getApplicationSettings();
  mpSplitter->restoreState(pSettings->value("welcomePage/splitterState").toByteArray());
  mpRecentSplitter->restoreState(pSettings->value("welcomePage/recentSplitterState").toByteArray());
  // restoreState() also restores these properties, so set them afterwards.
  foreach (QSplitter *pSplitter, QList<QSplitter*>() << mpSplitter << mpRecentSplitter) {
    pSplitter->setChildrenCollapsible(false);
    pSplitter->setHandleWidth(16);
    pSplitter->setStyleSheet("QSplitter::handle { background-color: transparent; }");
  }
  /* Read the welcome page view settings */
  switch (OptionsDialog::instance()->getGeneralSettingsPage()->getWelcomePageView()) {
    case 2:
      mpSplitter->setOrientation(Qt::Vertical);
      break;
    case 1:
    default:
      mpSplitter->setOrientation(Qt::Horizontal);
      break;
  }
  mpLatestNewsFrame->installEventFilter(this);
  updateNewsWidth();
  updatePageLayout(width());
  // page
  QWidget *pPageWidget = new QWidget;
  pPageWidget->setMaximumWidth(maximumContentWidth);
  pPageWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
  QVBoxLayout *pPageLayout = new QVBoxLayout(pPageWidget);
  pPageLayout->setContentsMargins(24, 24, 24, 24);
  pPageLayout->setSpacing(24);
  pPageLayout->addLayout(pHeaderLayout);
  pPageLayout->addLayout(mpActionsLayout);
  QVBoxLayout *pExamplesLayout = new QVBoxLayout;
  pExamplesLayout->setSpacing(8);
  pExamplesLayout->addWidget(createTextLabel(tr("Try an example"), "section"));
  pExamplesLayout->addLayout(mpExamplesLayout);
  pPageLayout->addLayout(pExamplesLayout);
  pPageLayout->addWidget(mpSplitter);
  pPageLayout->addStretch(1);
  QWidget *pContentWidget = new QWidget;
  QHBoxLayout *pContentLayout = new QHBoxLayout(pContentWidget);
  pContentLayout->setContentsMargins(0, 0, 0, 0);
  pContentLayout->addStretch(1);
  pContentLayout->addWidget(pPageWidget, 100);
  pContentLayout->addStretch(1);
  // Issue #10235. Use QScrollArea so we can resize.
  QScrollArea *pScrollArea = new QScrollArea;
  pScrollArea->setFrameShape(QFrame::NoFrame);
  pScrollArea->setWidgetResizable(true);
  pScrollArea->setWidget(pContentWidget);
  QVBoxLayout *pMainLayout = new QVBoxLayout(this);
  pMainLayout->setContentsMargins(0, 0, 0, 0);
  pMainLayout->addWidget(pScrollArea);
}

/*!
 * \brief WelcomePageWidget::addRecentFilesListItems
 * Adds the recent file list items to list view.
 */
void WelcomePageWidget::addRecentFilesListItems()
{
  // remove list items first
  mpRecentItemsListWidget->clear();
  QSettings *pSettings = Utilities::getApplicationSettings();
  QList<QVariant> files = pSettings->value("recentFilesList/files").toList();
  int recentFilesSize = OptionsDialog::instance()->getGeneralSettingsPage()->getRecentFilesAndLatestNewsSizeSpinBox()->value();
  int numRecentFiles = qMin(files.size(), recentFilesSize);
  for (int i = 0; i < numRecentFiles; ++i) {
    RecentFile recentFile = qvariant_cast<RecentFile>(files[i]);
    QListWidgetItem *listItem = new QListWidgetItem(mpRecentItemsListWidget);
    listItem->setData(Qt::UserRole, recentFile.encoding);
    listItem->setData(Qt::UserRole + 1, recentFile.fileName);

    QToolButton *pCopyButton = new QToolButton;
    pCopyButton->setObjectName("RecentFileCopyButton");
    pCopyButton->setIcon(ResourceCache::getIcon(":/Resources/icons/copy.svg"));
    pCopyButton->setIconSize(Helper::iconSize);
    pCopyButton->setAutoRaise(true);
    pCopyButton->setToolTip(tr("Copy path"));
    QTimer *pCopyTimer = new QTimer(pCopyButton);
    pCopyTimer->setSingleShot(true);
    const QString filePath = recentFile.fileName;
    connect(pCopyButton, &QToolButton::clicked, this, [pCopyButton, pCopyTimer, filePath]() {
      QApplication::clipboard()->setText(filePath);
      pCopyButton->setIcon(ResourceCache::getIcon(":/Resources/icons/check.svg"));
      pCopyTimer->start(1000);
    });
    connect(pCopyTimer, &QTimer::timeout, pCopyButton, [pCopyButton]() {
      pCopyButton->setIcon(ResourceCache::getIcon(":/Resources/icons/copy.svg"));
    });

    const QFileInfo fileInfo(recentFile.fileName);
    const QString name = fileInfo.fileName().isEmpty() ? recentFile.fileName : fileInfo.fileName();
    QPushButton *pOpenButton = addListRow(mpRecentItemsListWidget, listItem, name, QDir::toNativeSeparators(fileInfo.path()),
                                          QDir::toNativeSeparators(recentFile.fileName), pCopyButton);
    connect(pOpenButton, &QPushButton::clicked, this, [this, listItem]() { openRecentFileItem(listItem); });
  }
  fitListHeight(mpRecentItemsListWidget);
  mpNoRecentFileLabel->setVisible(numRecentFiles <= 0);
  mpClearRecentFilesButton->setVisible(numRecentFiles > 0);
}

/*!
 * \brief WelcomePageWidget::addRecentModelsListItems
 * Adds the recent models list items to list view.
 */
void WelcomePageWidget::addRecentModelsListItems()
{
  // remove list items first
  mpRecentModelItemsListWidget->clear();
  QSettings *pSettings = Utilities::getApplicationSettings();
  QList<QVariant> models = pSettings->value("recentModelsList/models").toList();
  int recentModelsSize = OptionsDialog::instance()->getGeneralSettingsPage()->getRecentFilesAndLatestNewsSizeSpinBox()->value();
  int numRecentModels = qMin(models.size(), recentModelsSize);
  for (int i = 0; i < numRecentModels; ++i) {
    RecentFile recentModel = qvariant_cast<RecentFile>(models[i]);
    QListWidgetItem *listItem = new QListWidgetItem(mpRecentModelItemsListWidget);
    listItem->setData(Qt::UserRole, recentModel.encoding);
    listItem->setData(Qt::UserRole + 1, recentModel.path);
    listItem->setData(Qt::UserRole + 2, recentModel.fileName);
    const QString name = StringHandler::getLastWordAfterDot(recentModel.fileName);
    // a top level class has no package, show its file instead
    const QString details = name.compare(recentModel.fileName) == 0 ? QDir::toNativeSeparators(recentModel.path)
                                                                    : StringHandler::removeLastWordAfterDot(recentModel.fileName);
    QPushButton *pOpenButton = addListRow(mpRecentModelItemsListWidget, listItem, name, details,
                                          recentModel.fileName + "\n" + QDir::toNativeSeparators(recentModel.path));
    connect(pOpenButton, &QPushButton::clicked, this, [this, listItem]() { openRecentModelItem(listItem); });
  }
  fitListHeight(mpRecentModelItemsListWidget);
  mpNoRecentModelLabel->setVisible(numRecentModels <= 0);
  mpClearRecentModelsButton->setVisible(numRecentModels > 0);
}

QFrame* WelcomePageWidget::getLatestNewsFrame()
{
  return mpLatestNewsFrame;
}

QSplitter* WelcomePageWidget::getSplitter()
{
  return mpSplitter;
}

QSplitter* WelcomePageWidget::getRecentSplitter()
{
  return mpRecentSplitter;
}

/*!
 * \brief WelcomePageWidget::updatePageLayout
 * Arranges the action cards and the recent lists for the available width.
 * \param pageWidth
 */
void WelcomePageWidget::updatePageLayout(int pageWidth)
{
  const bool narrow = pageWidth < narrowPageWidth;
  mpRecentSplitter->setOrientation(narrow ? Qt::Vertical : Qt::Horizontal);
  const int columns = narrow ? 2 : 4;
  if (columns == mActionColumns) {
    return;
  }
  mActionColumns = columns;
  auto arrangeCards = [columns](QGridLayout *pLayout, const QList<QPushButton*> &cards) {
    foreach (QPushButton *pButton, cards) {
      pLayout->removeWidget(pButton);
    }
    for (int i = 0; i < cards.size(); ++i) {
      pLayout->addWidget(cards.at(i), i / columns, i % columns);
      pLayout->setColumnStretch(i, i < columns ? 1 : 0);
    }
  };
  arrangeCards(mpActionsLayout, mActionCards);
  arrangeCards(mpExamplesLayout, mExampleCards);
}

/*!
 * \brief WelcomePageWidget::openExample
 * Opens an example of the Modelica Standard Library. The library is loaded first if needed.
 * \param nameStructure
 */
void WelcomePageWidget::openExample(const QString &nameStructure)
{
  LibraryWidget *pLibraryWidget = MainWindow::instance()->getLibraryWidget();
  if (!pLibraryWidget->getLibraryTreeModel()->findLibraryTreeItem(nameStructure)) {
    pLibraryWidget->loadSystemLibrary("Modelica", "default");
  }
  MainWindow::instance()->showRecentModel(nameStructure, Helper::utf8, "");
}

/*!
 * \brief WelcomePageWidget::updateNewsWidth
 * Keeps the news narrow when they are beside the recent lists.
 */
void WelcomePageWidget::updateNewsWidth()
{
  const int maximumWidth = mpSplitter->orientation() == Qt::Horizontal ? maximumNewsWidth : QWIDGETSIZE_MAX;
  if (mpLatestNewsFrame->maximumWidth() != maximumWidth) {
    mpLatestNewsFrame->setMaximumWidth(maximumWidth);
    mpLatestNewsFrame->setMinimumWidth(maximumWidth == maximumNewsWidth ? minimumNewsWidth : 0);
  }
}

/*!
 * \brief WelcomePageWidget::resizeEvent
 * \param event
 */
void WelcomePageWidget::resizeEvent(QResizeEvent *event)
{
  QWidget::resizeEvent(event);
  updatePageLayout(event->size().width());
}

/*!
 * \brief WelcomePageWidget::eventFilter
 * The options dialog changes the orientation of the splitter, which moves or resizes the news.
 * \param pObject
 * \param pEvent
 * \return
 */
bool WelcomePageWidget::eventFilter(QObject *pObject, QEvent *pEvent)
{
  if (pObject == mpLatestNewsFrame
      && (pEvent->type() == QEvent::Move || pEvent->type() == QEvent::Resize || pEvent->type() == QEvent::Show)) {
    updateNewsWidth();
  }
  return QWidget::eventFilter(pObject, pEvent);
}

/*!
 * \brief WelcomePageWidget::addLatestNewsListItems
 * Requests the latest news.
 */
void WelcomePageWidget::addLatestNewsListItems()
{
  mpLatestNewsListWidget->clear();
  fitListHeight(mpLatestNewsListWidget);
#if !defined(__EMSCRIPTEN__)
  /* if show latest news settings is not set then don't fetch the latest news items. */
  if (OptionsDialog::instance()->getGeneralSettingsPage()->getShowLatestNewsCheckBox()->isChecked()) {
    mpNoLatestNewsLabel->setVisible(true);
    mpNoLatestNewsLabel->setText(tr("Loading news..."));
    QUrl newsUrl("https://openmodelica.org/tags/news/index.xml");
    mpLatestNewsNetworkAccessManager->get(QNetworkRequest(newsUrl));
  }
#else
  // Cross-origin fetch is CORS-blocked on wasm and the failed XHR crashes the
  // Qt event dispatcher; skip news on the web build.
  mpNoLatestNewsLabel->setVisible(true);
  mpNoLatestNewsLabel->setText(tr("Latest news is unavailable in the web version."));
#endif
}

/*!
 * \brief WelcomePageWidget::readLatestNewsXML
 * Fills the news list from the reply.
 * \param pNetworkReply
 */
void WelcomePageWidget::readLatestNewsXML(QNetworkReply *pNetworkReply)
{
  int maxNewsSize = OptionsDialog::instance()->getGeneralSettingsPage()->getRecentFilesAndLatestNewsSizeSpinBox()->value();
  if (pNetworkReply->error() == QNetworkReply::HostNotFoundError) {
    mpNoLatestNewsLabel->setVisible(true);
    mpNoLatestNewsLabel->setText(tr("No news without an internet connection."));
  } else if (pNetworkReply->error() == QNetworkReply::NoError) {
    QByteArray response(pNetworkReply->readAll());
    QXmlStreamReader xml(response);
    int count = 0;
    QString title, link;
    QDateTime pubDateTime, endDateTime;
    while (!xml.atEnd()) {
      xml.readNext();
      if (xml.tokenType() == QXmlStreamReader::StartElement) {
        if (xml.name() == QString("item")) {
          title = "";
          link = "";
          pubDateTime = QDateTime();
          endDateTime = QDateTime();
          // read everything inside item
          xml.readNext();
          if (xml.name() == QString("title")) {
            title = xml.readElementText();
          }
          xml.readNext();
          if (xml.name() == QString("link")) {
            link = xml.readElementText();
          }
          xml.readNext();
          if (xml.name() == QString("pubDate")) {
            pubDateTime = QDateTime::fromString(xml.readElementText(), Qt::RFC2822Date);
          }
          xml.readNext();
          if (xml.name() == QString("endDate")) {
            endDateTime = QDateTime::fromString(xml.readElementText(), Qt::RFC2822Date);
          }
        }
      } else if (xml.tokenType() == QXmlStreamReader::EndElement) {
        if (xml.name() == QString("item")) {
          // add the item to the list view
          QListWidgetItem *listItem = new QListWidgetItem(mpLatestNewsListWidget);
          QString date;
          if (pubDateTime.isValid() && endDateTime.isValid()) {
            date = QLocale::c().toString(pubDateTime, "yyyy-MM-dd") + " - " + QLocale::c().toString(endDateTime, "yyyy-MM-dd");
          } else if (pubDateTime.isValid()) {
            date = QLocale::c().toString(pubDateTime, "yyyy-MM-dd");
          }
          listItem->setData(Qt::UserRole, link);
          QPushButton *pOpenButton = addListRow(mpLatestNewsListWidget, listItem, title, date, title);
          connect(pOpenButton, &QPushButton::clicked, this, [this, listItem]() { openLatestNewsItem(listItem); });
          count++;
          // if reached max news size
          if (count >= maxNewsSize) {
            break;
          }
        }
      }
    }
    mpNoLatestNewsLabel->setVisible(count == 0);
    mpNoLatestNewsLabel->setText(tr("No news right now."));
  } else {
    mpNoLatestNewsLabel->setVisible(true);
    mpNoLatestNewsLabel->setText(QString(Helper::error).append(" - ").append(pNetworkReply->errorString()));
  }
  fitListHeight(mpLatestNewsListWidget);
  pNetworkReply->deleteLater();
}

void WelcomePageWidget::openRecentFileItem(QListWidgetItem *pItem)
{
  MainWindow::instance()->openFileFetchingFromCloud(pItem->data(Qt::UserRole + 1).toString(),
                                                    pItem->data(Qt::UserRole).toString());
}

void WelcomePageWidget::openRecentModelItem(QListWidgetItem *pItem)
{
  MainWindow::instance()->showRecentModel(pItem->data(Qt::UserRole + 2).toString(), pItem->data(Qt::UserRole).toString(), pItem->data(Qt::UserRole + 1).toString());
}

void WelcomePageWidget::openLatestNewsItem(QListWidgetItem *pItem)
{
  QUrl url(pItem->data(Qt::UserRole).toString());
  QDesktopServices::openUrl(url);
}
