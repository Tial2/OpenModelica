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

#include "Util/CommandPalette.h"
#include "MainWindow.h"
#include "Modeling/LibraryTreeWidget.h"
#include "Modeling/ModelWidgetContainer.h"
#include "Options/OptionsDialog.h"
#include "Util/Style.h"

#include <QFrame>
#include <QKeyEvent>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QScreen>
#include <QStyledItemDelegate>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidgetAction>

#include <algorithm>

namespace CommandPaletteHelper {
enum ItemRole {
  PathRole = Qt::UserRole + 1,
  ShortcutRole,
  CommandIndexRole, // index in the list of commands, -1 for a library class
  ClassNameRole
};
const int maximumClassResults = 30;

/*!
 * \brief cleanText
 * Returns the text of an action without the mnemonic and without the shortcut column.
 * \param text
 * \return
 */
QString cleanText(const QString &text)
{
  const QString label = text.section('\t', 0, 0);
  QString result;
  result.reserve(label.size());
  for (int i = 0; i < label.size(); ++i) {
    if (label.at(i) == '&') {
      // && is a literal ampersand
      if (i + 1 < label.size() && label.at(i + 1) == '&') {
        result.append('&');
        ++i;
      }
      continue;
    }
    result.append(label.at(i));
  }
  return result.trimmed();
}

/*!
 * \brief wordScore
 * Scores how well one search word matches a text. 0 means no match.
 * \param word
 * \param text
 * \param allowFuzzy - also accept a text that contains the letters of the word in order.
 * \return
 */
int wordScore(const QString &word, const QString &text, bool allowFuzzy)
{
  const int index = text.indexOf(word, 0, Qt::CaseInsensitive);
  if (index == 0) {
    return (text.size() == word.size() ? 1100 : 1000) - qMin(int(text.size()), 100);
  } else if (index > 0) {
    // the start of a word ranks higher than the middle of a word
    return (text.at(index - 1).isLetterOrNumber() ? 500 : 800) - qMin(int(text.size()), 100);
  }
  if (allowFuzzy && word.size() > 1) {
    int wordIndex = 0;
    for (int i = 0; i < text.size() && wordIndex < word.size(); ++i) {
      if (text.at(i).toLower() == word.at(wordIndex).toLower()) {
        ++wordIndex;
      }
    }
    if (wordIndex == word.size()) {
      return 200 - qMin(int(text.size()), 100);
    }
  }
  return 0;
}

/*!
 * \brief score
 * Scores a result for the search words. Every word has to match the text or the path.
 * \param words
 * \param text
 * \param path
 * \param allowFuzzy
 * \return 0 when the result does not match.
 */
int score(const QStringList &words, const QString &text, const QString &path, bool allowFuzzy)
{
  int total = 0;
  bool textMatched = false;
  for (const QString &word : words) {
    int value = wordScore(word, text, allowFuzzy);
    if (value > 0) {
      textMatched = true;
    } else if (path.contains(word, Qt::CaseInsensitive)) {
      value = 50;
    } else {
      return 0;
    }
    total += value;
  }
  if (!textMatched) {
    // a match in the path alone is listed last
    return 1;
  }
  return total / words.size();
}

/*!
 * \class ResultDelegate
 * \brief Paints the icon, name, menu path and shortcut of a result on one line.
 */
class ResultDelegate : public QStyledItemDelegate
{
public:
  explicit ResultDelegate(QObject *pParent) : QStyledItemDelegate(pParent) {}

  virtual QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
  {
    Q_UNUSED(index);
    return QSize(200, qMax(32, option.fontMetrics.height() + 12));
  }

  virtual void paint(QPainter *pPainter, const QStyleOptionViewItem &option, const QModelIndex &index) const override
  {
    const bool enabled = index.flags() & Qt::ItemIsEnabled;
    pPainter->save();
    pPainter->setRenderHint(QPainter::Antialiasing, true);
    if (enabled && (option.state & (QStyle::State_Selected | QStyle::State_MouseOver))) {
      pPainter->setPen(Qt::NoPen);
      pPainter->setBrush((option.state & QStyle::State_Selected) ? Style::accentSoftColor() : Style::hoverColor());
      pPainter->drawRoundedRect(option.rect.adjusted(4, 1, -4, -1), 6, 6);
    }
    QRect rect = option.rect.adjusted(12, 0, -12, 0);
    // icon
    const int iconSize = 16;
    const QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
    if (!icon.isNull()) {
      icon.paint(pPainter, QRect(rect.left(), rect.center().y() - iconSize / 2, iconSize, iconSize), Qt::AlignCenter,
                 enabled ? QIcon::Normal : QIcon::Disabled);
    }
    rect.setLeft(rect.left() + iconSize + 12);
    pPainter->setFont(option.font);
    // shortcut
    const QString shortcut = index.data(ShortcutRole).toString();
    const QColor mutedColor = enabled ? Style::textMutedColor() : Style::textDisabledColor();
    if (!shortcut.isEmpty()) {
      pPainter->setPen(mutedColor);
      pPainter->drawText(rect, Qt::AlignVCenter | Qt::AlignRight, shortcut);
      rect.setRight(rect.right() - option.fontMetrics.horizontalAdvance(shortcut) - 16);
    }
    // name
    const QString text = option.fontMetrics.elidedText(index.data(Qt::DisplayRole).toString(), Qt::ElideRight, rect.width());
    pPainter->setPen(enabled ? Style::textColor() : Style::textDisabledColor());
    pPainter->drawText(rect, Qt::AlignVCenter | Qt::AlignLeft, text);
    rect.setLeft(rect.left() + option.fontMetrics.horizontalAdvance(text) + 12);
    // menu path or package
    if (rect.width() > 40) {
      pPainter->setPen(mutedColor);
      pPainter->drawText(rect, Qt::AlignVCenter | Qt::AlignLeft,
                         option.fontMetrics.elidedText(index.data(PathRole).toString(), Qt::ElideMiddle, rect.width()));
    }
    pPainter->restore();
  }
};

/*!
 * \brief isItemEnabled
 * Returns true if the item can be activated.
 * \param pListWidgetItem
 * \return
 */
bool isItemEnabled(const QListWidgetItem *pListWidgetItem)
{
  return pListWidgetItem && (pListWidgetItem->flags() & Qt::ItemIsEnabled);
}
} // namespace CommandPaletteHelper

/*!
 * \brief CommandPalette::CommandPalette
 * \param pParent
 */
CommandPalette::CommandPalette(QWidget *pParent)
  : QDialog(pParent, Qt::Popup | Qt::FramelessWindowHint)
{
  setObjectName("CommandPalette");
  setWindowTitle(tr("Search commands and blocks"));
  // search field
  mpSearchTextBox = new QLineEdit;
  mpSearchTextBox->setObjectName("CommandPaletteSearchTextBox");
  mpSearchTextBox->setPlaceholderText(tr("Search commands and blocks"));
  mpSearchTextBox->setAccessibleName(tr("Search commands and blocks"));
  mpSearchTextBox->setClearButtonEnabled(true);
  mpSearchTextBox->setMinimumHeight(32);
  mpSearchTextBox->addAction(QIcon(":/Resources/icons/search.svg"), QLineEdit::LeadingPosition);
  mpSearchTextBox->installEventFilter(this);
  connect(mpSearchTextBox, &QLineEdit::textChanged, this, &CommandPalette::updateResults);
  // results
  mpResultsListWidget = new QListWidget;
  mpResultsListWidget->setObjectName("CommandPaletteResults");
  mpResultsListWidget->setAccessibleName(tr("Results"));
  mpResultsListWidget->setItemDelegate(new CommandPaletteHelper::ResultDelegate(mpResultsListWidget));
  mpResultsListWidget->setFrameShape(QFrame::NoFrame);
  mpResultsListWidget->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  mpResultsListWidget->setUniformItemSizes(true);
  mpResultsListWidget->setMouseTracking(true);
  // the search field keeps the focus, the arrow keys are forwarded to the list
  mpResultsListWidget->setFocusPolicy(Qt::NoFocus);
  connect(mpResultsListWidget, &QListWidget::itemClicked, this, &CommandPalette::activateItem);
  // layout
  QFrame *pCardFrame = new QFrame;
  pCardFrame->setProperty("role", "card");
  QVBoxLayout *pCardLayout = new QVBoxLayout(pCardFrame);
  pCardLayout->setContentsMargins(8, 8, 8, 8);
  pCardLayout->setSpacing(8);
  pCardLayout->addWidget(mpSearchTextBox);
  pCardLayout->addWidget(mpResultsListWidget, 1);
  QVBoxLayout *pMainLayout = new QVBoxLayout(this);
  pMainLayout->setContentsMargins(0, 0, 0, 0);
  pMainLayout->addWidget(pCardFrame);
}

/*!
 * \brief CommandPalette::popup
 * Collects the commands and shows the popup near the top centre of the parent window.
 */
void CommandPalette::popup()
{
  collectCommands();
  mLibraryClasses.clear();
  mLibraryClassesCollected = false;
  const bool signalsState = mpSearchTextBox->blockSignals(true);
  mpSearchTextBox->clear();
  mpSearchTextBox->blockSignals(signalsState);
  updateResults(QString());

  const QWidget *pParentWidget = parentWidget();
  if (pParentWidget) {
    const int popupWidth = qBound(280, pParentWidget->width() - 32, 640);
    const int popupHeight = qBound(200, pParentWidget->height() - 120, 440);
    resize(popupWidth, popupHeight);
    QPoint position = pParentWidget->mapToGlobal(QPoint((pParentWidget->width() - popupWidth) / 2, 64));
    if (const QScreen *pScreen = pParentWidget->screen()) {
      const QRect available = pScreen->availableGeometry();
      position.setX(qMax(available.left(), qMin(position.x(), available.right() - popupWidth)));
      position.setY(qMax(available.top(), qMin(position.y(), available.bottom() - popupHeight)));
    }
    move(position);
  }
  show();
  mpSearchTextBox->setFocus(Qt::PopupFocusReason);
}

/*!
 * \brief CommandPalette::collectCommands
 * Collects the actions of the menu bar and then those that only exist in a toolbar.
 */
void CommandPalette::collectCommands()
{
  mCommands.clear();
  QSet<QAction*> seenActions;
  MainWindow *pMainWindow = MainWindow::instance();
  foreach (QAction *pAction, pMainWindow->menuBar()->actions()) {
    collectAction(pAction, QString(), &seenActions);
  }
  foreach (QToolBar *pToolBar, pMainWindow->findChildren<QToolBar*>(QString(), Qt::FindDirectChildrenOnly)) {
    foreach (QAction *pAction, pToolBar->actions()) {
      QToolButton *pToolButton = qobject_cast<QToolButton*>(pToolBar->widgetForAction(pAction));
      if (qobject_cast<QWidgetAction*>(pAction)) {
        // a button with a menu
        if (pToolButton) {
          collectAction(pToolButton->defaultAction(), pToolBar->windowTitle(), &seenActions);
          collectMenu(pToolButton->menu(), pToolBar->windowTitle(), &seenActions);
        }
      } else {
        collectAction(pAction, pToolBar->windowTitle(), &seenActions);
      }
    }
  }
}

/*!
 * \brief CommandPalette::collectMenu
 * Collects the actions of a menu and its submenus.
 * \param pMenu
 * \param path
 * \param pSeenActions
 */
void CommandPalette::collectMenu(QMenu *pMenu, const QString &path, QSet<QAction*> *pSeenActions)
{
  if (!pMenu) {
    return;
  }
  foreach (QAction *pAction, pMenu->actions()) {
    collectAction(pAction, path, pSeenActions);
  }
}

/*!
 * \brief CommandPalette::collectAction
 * Adds an action to the list of commands. Follows the submenu if the action has one.
 * \param pAction
 * \param path
 * \param pSeenActions
 */
void CommandPalette::collectAction(QAction *pAction, const QString &path, QSet<QAction*> *pSeenActions)
{
  if (!pAction || pAction->isSeparator() || !pAction->isVisible() || pSeenActions->contains(pAction)) {
    return;
  }
  pSeenActions->insert(pAction);
  const QString text = CommandPaletteHelper::cleanText(pAction->text());
  if (QMenu *pMenu = pAction->menu()) {
    collectMenu(pMenu, path.isEmpty() ? text : QString("%1 > %2").arg(path, text), pSeenActions);
    return;
  }
  // the palette does not list itself
  if (text.isEmpty() || pAction->objectName().compare(QStringLiteral("CommandPaletteAction")) == 0) {
    return;
  }
  Command command;
  command.mpAction = pAction;
  command.mText = text;
  command.mPath = path;
  command.mShortcut = pAction->shortcut().toString(QKeySequence::NativeText);
  if (command.mShortcut.isEmpty()) {
    // actions whose shortcut is handled elsewhere show it after a tab
    command.mShortcut = pAction->text().section('\t', 1, 1);
  }
  mCommands.append(command);
}

/*!
 * \brief CommandPalette::collectLibraryClasses
 * Collects the names of the visible Modelica classes below the item.
 * Only names are stored since the library tree can change while the popup is open.
 * \param pLibraryTreeItem
 */
void CommandPalette::collectLibraryClasses(LibraryTreeItem *pLibraryTreeItem)
{
  GeneralSettingsPage *pGeneralSettingsPage = OptionsDialog::instance()->getGeneralSettingsPage();
  const bool showHiddenClasses = pGeneralSettingsPage->getShowHiddenClasses();
  const bool showProtectedClasses = pGeneralSettingsPage->getShowProtectedClasses();
  QList<LibraryTreeItem*> items = pLibraryTreeItem->childrenItems();
  while (!items.isEmpty()) {
    LibraryTreeItem *pChildLibraryTreeItem = items.takeLast();
    if (!pChildLibraryTreeItem || !pChildLibraryTreeItem->isModelica() || pChildLibraryTreeItem->isInternal()) {
      continue;
    }
    // same rules as LibraryTreeProxyModel::filterAcceptsRow
    if ((pChildLibraryTreeItem->getAccess() == LibraryTreeItem::hide && !(showHiddenClasses && !pChildLibraryTreeItem->isEncryptedClass()))
        || (pChildLibraryTreeItem->isProtected() && !showProtectedClasses)) {
      continue;
    }
    LibraryClass libraryClass;
    libraryClass.mName = pChildLibraryTreeItem->getName();
    libraryClass.mNameStructure = pChildLibraryTreeItem->getNameStructure();
    mLibraryClasses.append(libraryClass);
    items.append(pChildLibraryTreeItem->childrenItems());
  }
}

/*!
 * \brief CommandPalette::moveSelection
 * Moves the selection up or down and skips the disabled results.
 * \param step
 */
void CommandPalette::moveSelection(int step)
{
  const int direction = step < 0 ? -1 : 1;
  int remaining = qAbs(step);
  int target = mpResultsListWidget->currentRow();
  for (int row = target + direction; row >= 0 && row < mpResultsListWidget->count() && remaining > 0; row += direction) {
    if (CommandPaletteHelper::isItemEnabled(mpResultsListWidget->item(row))) {
      target = row;
      --remaining;
    }
  }
  if (target >= 0) {
    mpResultsListWidget->setCurrentRow(target);
  }
}

/*!
 * \brief CommandPalette::updateResults
 * Lists the commands and library classes that match the text, the best match first and disabled commands last.
 * \param text
 */
void CommandPalette::updateResults(const QString &text)
{
  struct Result
  {
    bool mEnabled;
    int mScore;
    int mCommandIndex;
    int mClassIndex;
  };
  auto isBetter = [](const Result &first, const Result &second) {
    if (first.mEnabled != second.mEnabled) {
      return first.mEnabled;
    }
    return first.mScore > second.mScore;
  };

  const QStringList words = text.simplified().split(' ', Qt::SkipEmptyParts);
  QList<Result> results;
  for (int i = 0; i < mCommands.size(); ++i) {
    const Command &command = mCommands.at(i);
    const int score = words.isEmpty() ? 1 : CommandPaletteHelper::score(words, command.mText, command.mPath, true);
    if (score > 0 && command.mpAction) {
      results.append(Result{command.mpAction->isEnabled(), score, i, -1});
    }
  }
  // one letter matches too many classes to be useful
  if (text.trimmed().size() > 1) {
    LibraryTreeModel *pLibraryTreeModel = MainWindow::instance()->getLibraryWidget()->getLibraryTreeModel();
    if (!mLibraryClassesCollected) {
      mLibraryClassesCollected = true;
      collectLibraryClasses(pLibraryTreeModel->getRootLibraryTreeItem());
    }
    QList<Result> classResults;
    for (int i = 0; i < mLibraryClasses.size(); ++i) {
      const LibraryClass &libraryClass = mLibraryClasses.at(i);
      int score = CommandPaletteHelper::score(words, libraryClass.mName, libraryClass.mNameStructure, false);
      if (score > 0) {
        // examples come after the blocks they use
        if (libraryClass.mNameStructure.contains(QLatin1String(".Examples."))) {
          score = qMax(1, score - 100);
        }
        classResults.append(Result{true, score, -1, i});
      }
    }
    std::stable_sort(classResults.begin(), classResults.end(), isBetter);
    results.append(classResults.mid(0, CommandPaletteHelper::maximumClassResults));
  }
  // stable, so commands with the same score keep the order of the menus
  std::stable_sort(results.begin(), results.end(), isBetter);

  mpResultsListWidget->clear();
  for (const Result &result : results) {
    QListWidgetItem *pListWidgetItem = new QListWidgetItem;
    pListWidgetItem->setData(CommandPaletteHelper::CommandIndexRole, result.mCommandIndex);
    if (result.mCommandIndex >= 0) {
      const Command &command = mCommands.at(result.mCommandIndex);
      pListWidgetItem->setText(command.mText);
      pListWidgetItem->setIcon(command.mpAction->icon());
      pListWidgetItem->setData(CommandPaletteHelper::PathRole, command.mPath);
      pListWidgetItem->setData(CommandPaletteHelper::ShortcutRole, command.mShortcut);
    } else {
      const LibraryClass &libraryClass = mLibraryClasses.at(result.mClassIndex);
      LibraryTreeItem *pLibraryTreeItem = MainWindow::instance()->getLibraryWidget()->getLibraryTreeModel()->findLibraryTreeItem(libraryClass.mNameStructure);
      if (!pLibraryTreeItem) {
        delete pListWidgetItem;
        continue;
      }
      pListWidgetItem->setText(libraryClass.mName);
      pListWidgetItem->setIcon(pLibraryTreeItem->getLibraryTreeItemIcon());
      pListWidgetItem->setData(CommandPaletteHelper::PathRole, StringHandler::removeLastWordAfterDot(libraryClass.mNameStructure));
      pListWidgetItem->setData(CommandPaletteHelper::ClassNameRole, libraryClass.mNameStructure);
    }
    if (!result.mEnabled) {
      pListWidgetItem->setFlags(Qt::NoItemFlags);
    }
    mpResultsListWidget->addItem(pListWidgetItem);
  }
  if (mpResultsListWidget->count() == 0) {
    QListWidgetItem *pListWidgetItem = new QListWidgetItem(tr("No matching command or block"));
    pListWidgetItem->setFlags(Qt::NoItemFlags);
    mpResultsListWidget->addItem(pListWidgetItem);
  }
  // enabled results come first
  if (CommandPaletteHelper::isItemEnabled(mpResultsListWidget->item(0))) {
    mpResultsListWidget->setCurrentRow(0);
  }
  mpResultsListWidget->scrollToTop();
}

/*!
 * \brief CommandPalette::activateItem
 * Closes the popup and then triggers the command or opens the library class.
 * \param pListWidgetItem
 */
void CommandPalette::activateItem(QListWidgetItem *pListWidgetItem)
{
  if (!CommandPaletteHelper::isItemEnabled(pListWidgetItem)) {
    return;
  }
  const int commandIndex = pListWidgetItem->data(CommandPaletteHelper::CommandIndexRole).toInt();
  const QString className = pListWidgetItem->data(CommandPaletteHelper::ClassNameRole).toString();
  QPointer<QAction> pAction;
  if (commandIndex >= 0 && commandIndex < mCommands.size()) {
    pAction = mCommands.at(commandIndex).mpAction;
  }
  hide();
  // run it after the popup is gone, the command can open a dialog of its own
  QTimer::singleShot(0, MainWindow::instance(), [pAction, className]() {
    if (pAction) {
      if (pAction->isEnabled()) {
        pAction->trigger();
      }
    } else if (!className.isEmpty()) {
      MainWindow *pMainWindow = MainWindow::instance();
      // same check as when a class is double clicked in the library tree
      if (!pMainWindow->getModelWidgetContainer()->validateText()) {
        return;
      }
      LibraryTreeModel *pLibraryTreeModel = pMainWindow->getLibraryWidget()->getLibraryTreeModel();
      LibraryTreeItem *pLibraryTreeItem = pLibraryTreeModel->findLibraryTreeItem(className);
      if (pLibraryTreeItem) {
        pLibraryTreeModel->showModelWidget(pLibraryTreeItem);
      }
    }
  });
}

/*!
 * \brief CommandPalette::eventFilter
 * Handles the navigation keys of the search field.
 * \param pObject
 * \param pEvent
 * \return
 */
bool CommandPalette::eventFilter(QObject *pObject, QEvent *pEvent)
{
  if (pObject == mpSearchTextBox && pEvent->type() == QEvent::KeyPress) {
    QKeyEvent *pKeyEvent = static_cast<QKeyEvent*>(pEvent);
    switch (pKeyEvent->key()) {
      case Qt::Key_Down:
        moveSelection(1);
        return true;
      case Qt::Key_Up:
        moveSelection(-1);
        return true;
      case Qt::Key_PageDown:
        moveSelection(10);
        return true;
      case Qt::Key_PageUp:
        moveSelection(-10);
        return true;
      case Qt::Key_Return:
      case Qt::Key_Enter:
        activateItem(mpResultsListWidget->currentItem());
        return true;
      default:
        break;
    }
  }
  return QDialog::eventFilter(pObject, pEvent);
}
