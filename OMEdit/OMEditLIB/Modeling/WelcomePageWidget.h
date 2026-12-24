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

#ifndef WELCOMEPAGEWIDGET_H
#define WELCOMEPAGEWIDGET_H

#include <QList>
#include <QWidget>

class Label;
class NetworkAccessManager;
class QFrame;
class QGridLayout;
class QListWidget;
class QListWidgetItem;
class QNetworkReply;
class QPushButton;
class QSplitter;

class WelcomePageWidget : public QWidget
{
  Q_OBJECT
public:
  WelcomePageWidget(QWidget *pParent = 0);
  void addRecentFilesListItems();
  void addRecentModelsListItems();
  QFrame* getLatestNewsFrame();
  QSplitter* getSplitter();
  QSplitter* getRecentSplitter();

  // QWidget interface
  /* This tells QMainWindow: "I'm happy with very little height",
   * so when state is restored the messages dock gets the height you saved rather than being squeezed by the central widget.
   * The widget itself will still expand to fill whatever space QMainWindow actually gives it.
   * minimumSizeHint() only affects the negotiation during layout/restore, not the final rendered size.
   */
  virtual QSize minimumSizeHint() const override { return QSize(200, 50); }
protected:
  virtual void resizeEvent(QResizeEvent *event) override;
  virtual bool eventFilter(QObject *pObject, QEvent *pEvent) override;
private:
  QList<QPushButton*> mActionCards;
  QGridLayout *mpActionsLayout;
  QList<QPushButton*> mExampleCards;
  QGridLayout *mpExamplesLayout;
  int mActionColumns = 0;
  QPushButton *mpClearRecentFilesButton;
  QPushButton *mpClearRecentModelsButton;
  Label *mpNoRecentFileLabel;
  QListWidget *mpRecentItemsListWidget;
  Label *mpNoRecentModelLabel;
  QListWidget *mpRecentModelItemsListWidget;
  QFrame *mpLatestNewsFrame;
  Label *mpNoLatestNewsLabel;
  QListWidget *mpLatestNewsListWidget;
  NetworkAccessManager *mpLatestNewsNetworkAccessManager;
  QSplitter *mpSplitter;
  QSplitter *mpRecentSplitter;

  void updatePageLayout(int pageWidth);
  void updateNewsWidth();
public slots:
  void addLatestNewsListItems();
  void openExample(const QString &nameStructure);
private slots:
  void readLatestNewsXML(QNetworkReply *pNetworkReply);
  void openRecentFileItem(QListWidgetItem *pItem);
  void openRecentModelItem(QListWidgetItem *pItem);
  void openLatestNewsItem(QListWidgetItem *pItem);
};

#endif // WELCOMEPAGEWIDGET_H
