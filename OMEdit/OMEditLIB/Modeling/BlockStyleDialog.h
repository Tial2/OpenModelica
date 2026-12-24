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

#ifndef BLOCKSTYLEDIALOG_H
#define BLOCKSTYLEDIALOG_H

#include "Util/BlockStyle.h"

#include <QDialog>
#include <QHash>
#include <QList>

class QCheckBox;
class QComboBox;
class QFrame;
class QGridLayout;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QRadioButton;
class QSlider;
class QToolButton;

/*!
 * \class BlockStyleDialog
 * \brief Chooses how all blocks and wires look. The open diagrams show each change at once.
 */
class BlockStyleDialog : public QDialog
{
  Q_OBJECT
public:
  explicit BlockStyleDialog(QWidget *pParent = nullptr);
private:
  BlockStyle::Settings mOriginalSettings;
  bool mUpdating = false;
  QListWidget *mpPresetsListWidget;
  QLabel *mpPreviewLabel;
  QComboBox *mpPaletteComboBox;
  QComboBox *mpSheetComboBox;
  QSlider *mpLineWidthSlider;
  QSlider *mpCornerRadiusSlider;
  QCheckBox *mpFlatFillsCheckBox;
  QCheckBox *mpCardCheckBox;
  QCheckBox *mpShadowCheckBox;
  QComboBox *mpPortShapeComboBox;
  QSlider *mpPortSizeSlider;
  QCheckBox *mpHorizontalLabelsCheckBox;
  QCheckBox *mpRoundedWiresCheckBox;

  void showSettings(const BlockStyle::Settings &settings);
  void updatePreview();
private slots:
  void presetChanged(QListWidgetItem *pItem);
  void settingChanged();
public slots:
  virtual void accept() override;
  virtual void reject() override;
};

/*!
 * \class BlockLookDialog
 * \brief Gives one block or all blocks of a class their own colors or picture.
 */
class BlockLookDialog : public QDialog
{
  Q_OBJECT
public:
  BlockLookDialog(const QList<Element*> &elements, QWidget *pParent = nullptr);
private:
  QStringList mBlockKeys;
  QStringList mClassKeys;
  QHash<QString, BlockStyle::Look> mOriginalLooks;
  BlockStyle::Look mLook;
  QList<QToolButton*> mLineColorButtons;
  QList<QToolButton*> mFillColorButtons;
  QLabel *mpPictureLabel;
  QPushButton *mpRemovePictureButton;
  QRadioButton *mpBlockRadioButton;
  QRadioButton *mpClassRadioButton;

  void addColorButtons(QGridLayout *pLayout, int row, const QString &title, const QStringList &colors, QList<QToolButton*> *pButtons, QColor *pColor);
  void updateButtons();
  void applyLook();
  void restoreLooks();
private slots:
  void choosePicture();
  void removePicture();
  void resetLook();
public slots:
  virtual void accept() override;
  virtual void reject() override;
};

#endif // BLOCKSTYLEDIALOG_H
