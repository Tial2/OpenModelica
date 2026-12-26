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
 * @author Quentin Huss <quentinhuss@hotmail.com>
 */

#include "QuickInsertWidget.h"
#include "MainWindow.h"
#include "Modeling/LibraryTreeWidget.h" // For LibraryTreeModel and LibraryTreeItem
#include "Options/OptionsDialog.h"
#include "Util/ResourceCache.h"
#include "Util/StringHandler.h"
#include "Util/Style.h"
#include <QApplication>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QTreeView>
#include <QScreen>
#include <QStandardItemModel>
#include <QVBoxLayout>

namespace
{

/*!
 * \brief getClassName
 * Extracts the class name (e.g., "Sine") from a full path
 * (e.g., "Modelica.Blocks.Sources.Sine").
 */
QString getClassName(const QString &fullPath)
{
  return StringHandler::getLastWordAfterDot(fullPath);
}

/*!
 * \brief getPath
 * Extracts the path (e.g., "Modelica.Blocks.Sources") from a full path
 * (e.g., "Modelica.Blocks.Sources.Sine").
 */
QString getPath(const QString &fullPath) { return StringHandler::removeLastWordAfterDot(fullPath); }

/*!
 * \brief calculateNameScore
 * Calculates a score for a simple name match (Exact, StartsWith, Contains).
 * \param pattern The search pattern (e.g., "Sine").
 * \param className The class name (e.g., "Sine").
 * \return An integer score (1000, 800, 500) or 0.
 */
int calculateNameScore(const QString &pattern, const QString &className)
{
  if (pattern.isEmpty() || className.isEmpty()) {
    return 0;
  }
  if (className.compare(pattern, Qt::CaseInsensitive) == 0) {
    return 1000;
  }
  if (className.startsWith(pattern, Qt::CaseInsensitive)) {
    return 800 - className.length();
  }
  if (className.contains(pattern, Qt::CaseInsensitive)) {
    return 500 - className.indexOf(pattern, 0, Qt::CaseInsensitive) - className.length();
  }
  return 0;
}

/*!
 * \brief calculateFuzzyPathScore
 * Calculates a score for a "fuzzy" path match.
 * Splits pattern and path by '.' and checks if all pattern parts
 * are found in the path parts in the correct order using 'startsWith'.
 * \param pattern The search pattern (e.g., "mult.for").
 * \param fullPath The full path (e.g., "Modelica.Mechanics.MultiBody.Forces.Force").
 * \return An integer score (max 700). Higher is better.
 */
int calculateFuzzyPathScore(const QString &pattern, const QString &fullPath)
{
  const QStringList patternParts = pattern.split('.');
  const QStringList pathParts = fullPath.split('.');

  if (patternParts.isEmpty()) {
    return 0;
  }

  int pathIdx = 0;
  for (const QString &part : patternParts) {
    bool partFound = false;
    while (pathIdx < pathParts.size()) {
      if (pathParts.at(pathIdx).startsWith(part, Qt::CaseInsensitive)) {
        partFound = true;
        pathIdx++;
        break;
      }
      pathIdx++;
    }
    if (!partFound) {
      return 0;
    }
  }
  return 700 - pathParts.size();
}

/*!
 * \brief rankingScore
 * Calculates a score for a match, used to rank search results.
 *
 * - If pattern contains no '.', it searches only the className (Prioritizing Exact/StartsWith).
 * (e.g., "Sine" -> calculateNameScore("Sine", "Sine"))
 *
 * - If pattern contains a '.', it triggers a hybrid path/name search.
 * (e.g., "mul.force" -> path "mul" vs target path AND name "force" vs target name)
 *
 * \param pattern The search pattern entered by the user.
 * \param className The *pure* class name (not the full path) being checked.
 * \param fullPath The full path (e.g. Modelica.Blocks.Examples.Sine)
 * \return An integer score. Higher is better.
 */
int rankingScore(const QString &pattern, const QString &className, const QString &fullPath)
{
  if (pattern.isEmpty()) {
    return 0;
  }

  int score = 0;

  if (pattern.contains('.')) {
    // Hybrid path/name search
    const int lastDot = pattern.lastIndexOf('.');
    const QString patternPath = pattern.left(lastDot);
    const QString patternName = pattern.mid(lastDot + 1);

    // An empty patternPath (e.g., query ".Sine") is always a valid path match.
    const bool pathMatch = patternPath.isEmpty()
                               ? true
                               : (calculateFuzzyPathScore(patternPath, getPath(fullPath)) > 0);

    if (pathMatch) {
      score = calculateNameScore(patternName, className);
    }
  } else {
    // Name-only search
    score = calculateNameScore(pattern, className);
  }

  if (score == 0) {
    return 0;
  }

  // Apply penalty for examples so they don't show up first for exact name matches
  if (fullPath.contains(".Examples.", Qt::CaseInsensitive)) {
    score = qMax(1, score - 100);
  }

  return score;
}
} // namespace

ModelItemDelegate::ModelItemDelegate(QObject *parent) : QStyledItemDelegate(parent) {}

/*!
 * \brief ModelItemDelegate::paint
 * Draws the icon, the class name and a muted line with the path and the description.
 */
void ModelItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const
{
  const int margin = 8;
  const int iconSize = 28;
  const QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
  const QString className = index.data(Qt::DisplayRole).toString();
  const QString path = index.data(Qt::UserRole).toString();
  const QString description = index.data(DescriptionRole).toString();
  QString details = path;
  if (!description.isEmpty()) {
    details = path.isEmpty() ? description : QString("%1 - %2").arg(path, description);
  }

  painter->save();
  painter->setRenderHint(QPainter::Antialiasing, true);

  // selection and hover
  const QRect rowRect = option.rect.adjusted(4, 1, -4, -1);
  if (option.state & (QStyle::State_Selected | QStyle::State_MouseOver)) {
    const bool selected = option.state.testFlag(QStyle::State_Selected);
    painter->setPen(selected ? QPen(Style::accentColor()) : QPen(Qt::NoPen));
    painter->setBrush(selected ? Style::accentSoftColor() : Style::hoverColor());
    painter->drawRoundedRect(QRectF(rowRect).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
  }

  const QRect iconRect(rowRect.left() + margin, rowRect.center().y() - iconSize / 2, iconSize, iconSize);
  if (!icon.isNull()) {
    icon.paint(painter, iconRect, Qt::AlignCenter);
  }

  QFont nameFont = option.font;
  nameFont.setWeight(QFont::DemiBold);
  const QFontMetrics nameMetrics(nameFont);
  const QFontMetrics detailsMetrics(option.font);
  const int textLeft = iconRect.right() + 1 + margin;
  const int textWidth = rowRect.right() - margin - textLeft;
  const int textTop = rowRect.top() + (rowRect.height() - nameMetrics.height() - detailsMetrics.height()) / 2;

  const QRect nameRect(textLeft, textTop, textWidth, nameMetrics.height());
  painter->setFont(nameFont);
  painter->setPen(Style::textColor());
  painter->drawText(nameRect, Qt::AlignVCenter | Qt::AlignLeft,
                    nameMetrics.elidedText(className, Qt::ElideRight, textWidth));

  const QRect detailsRect(textLeft, textTop + nameMetrics.height(), textWidth, detailsMetrics.height());
  painter->setFont(option.font);
  painter->setPen(option.palette.color(QPalette::PlaceholderText));
  painter->drawText(detailsRect, Qt::AlignVCenter | Qt::AlignLeft,
                    detailsMetrics.elidedText(details, Qt::ElideRight, textWidth));

  painter->restore();
}

QSize ModelItemDelegate::sizeHint(const QStyleOptionViewItem &option,
                                  const QModelIndex &index) const
{
  Q_UNUSED(index);
  const QFontMetrics fontMetrics(option.font);
  // two lines of text or the icon
  return QSize(option.rect.width(), qMax(2 * fontMetrics.height(), 28) + 12);
}

ClassNameFilterProxyModel::ClassNameFilterProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
  setDynamicSortFilter(true);
  sort(0, Qt::DescendingOrder);
}

/*!
 * \brief ClassNameFilterProxyModel::setRecentClasses
 * Sets the classes that are shown when the filter is empty.
 * \param recentClasses - the latest first.
 */
void ClassNameFilterProxyModel::setRecentClasses(const QStringList &recentClasses)
{
  mRecentScores.clear();
  for (int i = 0; i < recentClasses.size(); ++i) {
    mRecentScores.insert(recentClasses.at(i), recentClasses.size() - i);
  }
  mScores.clear();
  invalidate();
}

/*!
 * \brief ClassNameFilterProxyModel::setFilterString
 * Filters and sorts the classes. The score of a row depends on the pattern so the remaining rows must be sorted again.
 * \param pattern
 */
void ClassNameFilterProxyModel::setFilterString(const QString &pattern)
{
  mFuzzyPattern = pattern;
  mScores.clear();
  invalidate();
}

/*!
 * \brief ClassNameFilterProxyModel::score
 * Returns the score of the class, 0 if it should not be shown.
 * \param sourceIndex
 * \return
 */
int ClassNameFilterProxyModel::score(const QModelIndex &sourceIndex) const
{
  auto iterator = mScores.constFind(sourceIndex.row());
  if (iterator != mScores.constEnd()) {
    return iterator.value();
  }
  const QString fullPath = sourceIndex.data(Qt::DisplayRole).toString();
  const int newScore = mFuzzyPattern.isEmpty() ? mRecentScores.value(fullPath, 0)
                                               : rankingScore(mFuzzyPattern, getClassName(fullPath), fullPath);
  mScores.insert(sourceIndex.row(), newScore);
  return newScore;
}

bool ClassNameFilterProxyModel::filterAcceptsRow(int source_row,
                                                 const QModelIndex &source_parent) const
{
  return score(sourceModel()->index(source_row, 0, source_parent)) > 0;
}

bool ClassNameFilterProxyModel::lessThan(const QModelIndex &left, const QModelIndex &right) const
{
  return score(left) < score(right);
}

QVariant ClassNameFilterProxyModel::data(const QModelIndex &index, int role) const
{
  if (!index.isValid())
    return QVariant();

  QModelIndex sourceIndex = mapToSource(index);
  QString fullPath = sourceModel()->data(sourceIndex, Qt::DisplayRole).toString();

  switch (role) {
    case Qt::DecorationRole:
      // Requested by delegate for the icon
      return sourceModel()->data(sourceIndex, Qt::DecorationRole);

    case Qt::DisplayRole:
      // Requested by delegate for the main text (Class Name)
      return getClassName(fullPath);

    case Qt::UserRole:
      // Requested by delegate for the sub-text (Path)
      return getPath(fullPath);

    default:
      // Handle other roles (e.g., ToolTipRole) normally
      return QSortFilterProxyModel::data(index, role);
  }
}

Qt::ItemFlags ClassNameFilterProxyModel::flags(const QModelIndex &index) const
{
  // Make the items non-editable.
  return QSortFilterProxyModel::flags(index) & ~Qt::ItemIsEditable;
}

/*!
 * \brief QuickInsertWidget::QuickInsertWidget
 * A popup to search a block and add it to the diagram.
 * The search field keeps the focus, the arrow keys move the selection in the list.
 */
QuickInsertWidget::QuickInsertWidget(LibraryTreeModel *model, QWidget *parent)
    : QWidget(parent, Qt::Popup), mpLibraryTreeModel(model)
{
  setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
  setAttribute(Qt::WA_DeleteOnClose);

  mpSearchLineEdit = new QLineEdit;
  mpSearchLineEdit->setPlaceholderText(tr("Type to find a block"));
  mpSearchLineEdit->setClearButtonEnabled(true);
  mpSearchLineEdit->setMinimumHeight(30);
  mpSearchLineEdit->addAction(ResourceCache::getIcon(":/Resources/icons/search.svg"), QLineEdit::LeadingPosition);

  mpMessageLabel = new QLabel;
  mpMessageLabel->setProperty("role", "caption");

  mpResultsListView = new QListView;
  mpResultsListView->setFrameShape(QFrame::NoFrame);
  mpResultsListView->setFocusPolicy(Qt::NoFocus);
  mpResultsListView->setUniformItemSizes(true);
  mpResultsListView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  mpResultsListView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
  mpResultsListView->setMouseTracking(true);
  mpResultsListView->viewport()->setAttribute(Qt::WA_Hover);

  QLabel *pHintLabel = new QLabel(tr("Up and Down to choose, Enter to add, Esc to close"));
  pHintLabel->setProperty("role", "caption");

  // fill the source model before the proxy model listens to it
  mpSourceModel = new QStandardItemModel(this);
  populateModel();
  mpProxyModel = new ClassNameFilterProxyModel(this);
  mpProxyModel->setRecentClasses(MainWindow::instance()->getLibraryWidget()->getRecentClasses());
  mpProxyModel->setSourceModel(mpSourceModel);
  mpResultsListView->setModel(mpProxyModel);
  mpResultsListView->setItemDelegate(new ModelItemDelegate(this));

  // the frame draws the border of the popup
  QFrame *pFrame = new QFrame;
  pFrame->setProperty("role", "card");
  QVBoxLayout *pFrameLayout = new QVBoxLayout(pFrame);
  pFrameLayout->setContentsMargins(8, 8, 8, 8);
  pFrameLayout->setSpacing(8);
  pFrameLayout->addWidget(mpSearchLineEdit);
  pFrameLayout->addWidget(mpMessageLabel);
  mpLibraries = new QTreeView;
  mpLibraries->setHeaderHidden(true);
  mpLibraries->setEditTriggers(QAbstractItemView::NoEditTriggers);
  mpLibraries->setFrameShape(QFrame::NoFrame);
  mpLibraries->setUniformRowHeights(true);
  auto browser = new LibraryTreeProxyModel(MainWindow::instance()->getLibraryWidget(), true);
  browser->setParent(mpLibraries);
  browser->setSourceModel(mpLibraryTreeModel);
  mpLibraries->setModel(browser);
  connect(mpLibraries, &QTreeView::activated, this, [this, browser](const QModelIndex &index) {
    auto item = static_cast<LibraryTreeItem*>(browser->mapToSource(index).internalPointer());
    if (!item || item->isPartial() || item->isInternal() || !mSelectedClass.isEmpty()) return;
    const auto type = item->getRestriction();
    if (type != StringHandler::Model && type != StringHandler::Class && type != StringHandler::Connector
        && type != StringHandler::Record && type != StringHandler::Block) return;
    mSelectedClass = item->getNameStructure();
    MainWindow::instance()->getLibraryWidget()->addRecentClass(mSelectedClass);
    emit classSelected(mSelectedClass);
    close();
  });
  pFrameLayout->addWidget(mpLibraries, 1);
  pFrameLayout->addWidget(mpResultsListView, 1);
  pFrameLayout->addWidget(pHintLabel);
  QVBoxLayout *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(pFrame);

  connect(mpSearchLineEdit, &QLineEdit::textChanged, this, &QuickInsertWidget::onSearchTextChanged);
  connect(mpResultsListView, &QListView::clicked, this, &QuickInsertWidget::onListItemActivated);

  mpSearchLineEdit->installEventFilter(this);

  resize(460, 400);
  updateResults();
}

/*!
 * \brief QuickInsertWidget::populateModel
 * Adds the loaded classes that can be used as a component.
 */
void QuickInsertWidget::populateModel()
{
  std::function<void(const QModelIndex &)> recursive_populate =
      [&](const QModelIndex &parentIndex) {
        int rowCount = mpLibraryTreeModel->rowCount(parentIndex);
        for (int i = 0; i < rowCount; ++i) {
          QModelIndex index = mpLibraryTreeModel->index(i, 0, parentIndex);
          LibraryTreeItem *item = static_cast<LibraryTreeItem *>(index.internalPointer());

          if (item && item->isModelica() && !item->isPartial() && !item->isInternal()) {
            // Filtering logic taken from `LibraryTreeProxyModel::filterAcceptsRow`
            bool hide =
                ((item->getAccess() == LibraryTreeItem::hide &&
                  !(OptionsDialog::instance()->getGeneralSettingsPage()->getShowHiddenClasses() &&
                    !item->isEncryptedClass())) ||
                 (item->isProtected() &&
                  !OptionsDialog::instance()->getGeneralSettingsPage()->getShowProtectedClasses()));

            if (!hide) {
              const auto restriction = item->getRestriction();
              if (restriction == StringHandler::Model || restriction == StringHandler::Class ||
                  restriction == StringHandler::Connector || restriction == StringHandler::Record ||
                  restriction == StringHandler::Block) {

                QStandardItem *modelItem = new QStandardItem();
                // Store full path in DisplayRole (used for filtering/sorting)
                modelItem->setData(item->getNameStructure(), Qt::DisplayRole);
                // Store icon in DecorationRole (used by delegate)
                modelItem->setData(mpLibraryTreeModel->data(index, Qt::DecorationRole),
                                   Qt::DecorationRole);
                modelItem->setData(item->mClassInformation.comment, ModelItemDelegate::DescriptionRole);
                mpSourceModel->appendRow(modelItem);
              }
            }
          }
          if (mpLibraryTreeModel->hasChildren(index)) {
            recursive_populate(index);
          }
        }
      };
  recursive_populate(QModelIndex());
}

/*!
 * \brief QuickInsertWidget::showAt
 * Shows the popup at the global position, moved so that all of it is on the screen.
 * \param pos
 */
void QuickInsertWidget::showAt(const QPoint &pos)
{
  QScreen *pScreen = QGuiApplication::screenAt(pos);
  if (!pScreen) {
    pScreen = QGuiApplication::primaryScreen();
  }
  QPoint position = pos;
  if (pScreen) {
    const QRect available = pScreen->availableGeometry();
    resize(size().boundedTo(available.size()));
    position.setX(qMax(available.left(), qMin(pos.x(), available.right() + 1 - width())));
    position.setY(qMax(available.top(), qMin(pos.y(), available.bottom() + 1 - height())));
  }
  move(position);
  show();
  mpSearchLineEdit->setFocus();
  mpSearchLineEdit->selectAll();
}

QString QuickInsertWidget::getSelectedClass() const { return mSelectedClass; }

void QuickInsertWidget::keyPressEvent(QKeyEvent *event)
{
  if (event->key() == Qt::Key_Escape) {
    mSelectedClass.clear();
    close();
    event->accept();
  } else {
    QWidget::keyPressEvent(event);
  }
}

/*!
 * \brief QuickInsertWidget::eventFilter
 * Handles the keys that move the selection and add the selected class while the search field has the focus.
 * \param watched
 * \param event
 * \return
 */
bool QuickInsertWidget::eventFilter(QObject *watched, QEvent *event)
{
  if (watched != mpSearchLineEdit || event->type() != QEvent::KeyPress) {
    return QWidget::eventFilter(watched, event);
  }

  if (mpLibraries->isVisible()) {
    if (static_cast<QKeyEvent*>(event)->key() == Qt::Key_Down) {
      mpLibraries->setFocus();
      mpLibraries->setCurrentIndex(mpLibraries->model()->index(0, 0));
      return true;
    }
    return false;
  }
  switch (static_cast<QKeyEvent *>(event)->key()) {
    case Qt::Key_Down:
      moveSelection(1);
      return true;
    case Qt::Key_Up:
      moveSelection(-1);
      return true;
    case Qt::Key_PageDown:
      moveSelection(5);
      return true;
    case Qt::Key_PageUp:
      moveSelection(-5);
      return true;
    case Qt::Key_Return:
    case Qt::Key_Enter:
      onListItemActivated(mpResultsListView->currentIndex());
      return true;
    default:
      return QWidget::eventFilter(watched, event);
  }
}

/*!
 * \brief QuickInsertWidget::moveSelection
 * \param rows - the number of rows to move down, negative to move up.
 */
void QuickInsertWidget::moveSelection(int rows)
{
  const int rowCount = mpProxyModel->rowCount();
  if (rowCount > 0) {
    const int row = qBound(0, mpResultsListView->currentIndex().row() + rows, rowCount - 1);
    mpResultsListView->setCurrentIndex(mpProxyModel->index(row, 0));
  }
}

/*!
 * \brief QuickInsertWidget::updateResults
 * Selects the best result and updates the message above the list.
 */
void QuickInsertWidget::updateResults()
{
  const bool hasResults = mpProxyModel->rowCount() > 0;
  const bool hasQuery = !mpSearchLineEdit->text().trimmed().isEmpty();
  mpLibraries->setVisible(!hasQuery);
  mpResultsListView->setVisible(hasQuery);
  if (hasQuery && hasResults) {
    mpResultsListView->setCurrentIndex(mpProxyModel->index(0, 0));
    mpResultsListView->scrollToTop();
  }
  if (hasQuery) {
    mpMessageLabel->setText(tr("No blocks match your search"));
  } else {
    mpMessageLabel->setText(tr("Libraries · Double-click a component to insert it"));
  }
  mpMessageLabel->setVisible(!hasQuery || !hasResults);
}

void QuickInsertWidget::onSearchTextChanged(const QString &text)
{
  mpProxyModel->setFilterString(text.trimmed());
  updateResults();
}

void QuickInsertWidget::onListItemActivated(const QModelIndex &index)
{
  // the second click of a double click must not add the class again
  if (index.isValid() && mSelectedClass.isEmpty()) {
    QModelIndex sourceIndex = mpProxyModel->mapToSource(index);
    // Get the original full path from the source model
    mSelectedClass = mpProxyModel->sourceModel()->data(sourceIndex).toString();
    MainWindow::instance()->getLibraryWidget()->addRecentClass(mSelectedClass);
    emit classSelected(mSelectedClass);
    close();
  }
}
