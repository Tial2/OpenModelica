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

#ifndef BLOCKSTYLE_H
#define BLOCKSTYLE_H

#include <QColor>
#include <QHash>
#include <QObject>
#include <QPixmap>
#include <QString>
#include <QStringList>

class Element;
class GraphicsView;
class QPainter;
class QRectF;

/*!
 * \class BlockStyle
 * \brief How blocks and wires look in the diagrams.
 *
 * The style only changes how a diagram is painted. It never changes the model, so the Modelica annotations stay as they are.
 * The icon view always shows the original graphics since that is where they are edited.
 */
class BlockStyle : public QObject
{
  Q_OBJECT
public:
  enum Palette {OriginalPalette, SoftPalette, MonoPalette};
  enum PortShape {OriginalPort, SquarePort, CirclePort};
  enum Sheet {AutomaticSheet, LightSheet, DarkSheet, BlueprintSheet};

  //! The style of all blocks.
  struct Settings
  {
    QString mPreset;
    Palette mPalette = OriginalPalette;
    qreal mLineWidth = 1.0;
    int mCornerRadius = 0;
    bool mFlatFills = false;
    bool mCard = false;
    bool mShadow = false;
    PortShape mPortShape = OriginalPort;
    qreal mPortSize = 1.0;
    bool mHorizontalLabels = false;
    bool mRoundedWires = false;
    Sheet mSheet = AutomaticSheet;

    bool isSameLook(const Settings &settings) const;
  };

  //! The personal look of one block or of all blocks of a class.
  struct Look
  {
    QColor mLineColor;
    QColor mFillColor;
    QString mPicture;

    bool isEmpty() const {return !mLineColor.isValid() && !mFillColor.isValid() && mPicture.isEmpty();}
  };

  static BlockStyle* instance();
  static QStringList presets();
  static QString presetName(const QString &preset);
  static QString presetDescription(const QString &preset);
  static Settings presetSettings(const QString &preset);

  const Settings &settings() const {return mSettings;}
  void setSettings(const Settings &settings);
  void saveSettings();

  static QString blockKey(const Element *pElement);
  static QString classKey(const QString &className);
  Look look(const QString &key) const {return mLooks.value(key);}
  void setLook(const QString &key, const Look &look);
  void saveLooks();
  const Look *lookFor(Element *pRootElement) const;
  static QString importPicture(const QString &fileName, QString *pErrorString);
  const QPixmap &picture(const QString &fileName) const;

  // painting
  bool isStyled(GraphicsView *pGraphicsView) const;
  bool isDark(GraphicsView *pGraphicsView) const;
  static bool isDarkSheet(const Settings &settings);
  static QColor sheetColor(const Settings &settings);
  static QColor surroundColor(const Settings &settings);
  static QColor gridColor(const Settings &settings);
  static QColor cardColor(const Settings &settings, bool dark);
  static QColor cardBorderColor(const Settings &settings, bool dark);
  static QColor lineColor(const QColor &color, const Settings &settings, bool dark);
  static QColor fillColor(const QColor &color, const Settings &settings, bool dark);
  static QColor textColor(const QColor &color, const Settings &settings, bool dark);
  static void drawCard(QPainter *painter, const QRectF &rect, qreal radius, const QColor &fillColor, const QColor &borderColor, bool shadow);
  static void drawSample(QPainter *painter, const QRectF &rect, const Settings &settings);
signals:
  void changed();
  void settingsSaved();
private:
  Settings mSettings;
  QHash<QString, Look> mLooks;
  mutable QHash<QString, QPixmap> mPictures;

  explicit BlockStyle(QObject *pParent);
  void readSettings();
};

#endif // BLOCKSTYLE_H
