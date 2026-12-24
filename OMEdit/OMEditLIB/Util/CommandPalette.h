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

#ifndef COMMANDPALETTE_H
#define COMMANDPALETTE_H

#include <QAction>
#include <QDialog>
#include <QList>
#include <QPointer>
#include <QSet>
#include <QString>

class QLineEdit;
class QListWidget;
class QListWidgetItem;
class QMenu;
class LibraryTreeItem;

/*!
 * \class CommandPalette
 * \brief Search popup for every command of the main window and the loaded library classes.
 *
 * The commands are the actions of the menu bar and the toolbars. They are collected each time the
 * popup opens, so their enabled state and the dynamic menus are always current.
 */
class CommandPalette : public QDialog
{
  Q_OBJECT
public:
  explicit CommandPalette(QWidget *pParent);
  void popup();
protected:
  virtual bool eventFilter(QObject *pObject, QEvent *pEvent) override;
private:
  struct Command
  {
    QPointer<QAction> mpAction;
    QString mText;
    QString mPath;
    QString mShortcut;
  };
  struct LibraryClass
  {
    QString mName;
    QString mNameStructure;
  };

  QLineEdit *mpSearchTextBox;
  QListWidget *mpResultsListWidget;
  QList<Command> mCommands;
  QList<LibraryClass> mLibraryClasses;
  bool mLibraryClassesCollected = false;

  void collectCommands();
  void collectMenu(QMenu *pMenu, const QString &path, QSet<QAction*> *pSeenActions);
  void collectAction(QAction *pAction, const QString &path, QSet<QAction*> *pSeenActions);
  void collectLibraryClasses(LibraryTreeItem *pLibraryTreeItem);
  void moveSelection(int step);
private slots:
  void updateResults(const QString &text);
  void activateItem(QListWidgetItem *pListWidgetItem);
};

#endif // COMMANDPALETTE_H
