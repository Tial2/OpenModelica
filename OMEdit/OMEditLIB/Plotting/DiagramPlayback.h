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

#pragma once

#include <QPointer>
#include <QToolBar>

class Element;
class GraphicsView;
class LineAnnotation;
class VariablesWidget;

class DiagramPlayback : public QToolBar
{
  Q_OBJECT
public:
  DiagramPlayback(GraphicsView *view, const QList<LineAnnotation*> &connections);
  void draw(QPainter *painter);
  void chooseProbe(const QPoint &position, Element *element);
  static double connectionFlow(double start, double end, int startDegree, int endDegree);

protected:
  bool eventFilter(QObject *watched, QEvent *event) override;

private:
  struct Wire {
    QPointer<LineAnnotation> line;
    QString start, end;
    int startDegree, endDegree;
    double rate = 0;
    double phase = 0;
  };
  struct Probe {
    QString name;
    QString unit;
    QPointF anchor;
    QPoint offset;
    QRect hit;
  };
  GraphicsView *mpView;
  QPointer<VariablesWidget> mpVariables;
  QAction *mpArrows;
  QAction *mpClear;
  QList<Wire> mWires;
  QList<Probe> mProbes;
  double mTime = 0;
  quint64 mRevision = 0;
  bool mReady = false;
  int mDrag = -1;
  QPoint mPrevious;

  void advance(double time);
  void reset();
  void drawFlow(QPainter *painter, const Wire &wire) const;
  void drawProbe(QPainter *painter, Probe &probe);
  void showPicker(const QPoint &position, const QStringList &targets);
  void removeProbe(int index);
  bool hasResult() const;
};
