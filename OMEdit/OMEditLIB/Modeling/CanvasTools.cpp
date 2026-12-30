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

#include "CanvasTools.h"
#include "MainWindow.h"
#include "ModelWidgetContainer.h"
#include "LibraryTreeWidget.h"
#include "Commands.h"
#include "Annotations/LineAnnotation.h"
#include "Annotations/TextAnnotation.h"
#include "Annotations/BitmapAnnotation.h"
#include "Util/Utilities.h"

#include <QActionGroup>
#include <QKeyEvent>
#include <QTextDocument>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QFontDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QMenu>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPointer>
#include <QSettings>
#include <QToolButton>
#include <QToolTip>
#include <algorithm>
#include <functional>

namespace CanvasTools {

QColor selectColor(const QColor &initial, QWidget *parent)
{
  QDialog dialog(parent);
  dialog.setWindowTitle(QObject::tr("Select color"));
  auto layout = new QVBoxLayout(&dialog);
  layout->setContentsMargins(18, 18, 18, 16);
  layout->setSpacing(12);
  auto palette = new QGridLayout;
  palette->setSpacing(6);
  layout->addLayout(palette);
  auto row = new QHBoxLayout;
  layout->addLayout(row);
  auto preview = new QLabel;
  preview->setFixedSize(52, 30);
  row->addWidget(preview);
  row->addWidget(new QLabel(QObject::tr("Hex")));
  auto hex = new QLineEdit;
  hex->setMaxLength(7);
  row->addWidget(hex);
  auto more = new QPushButton(QObject::tr("More colors…"));
  row->addWidget(more);
  auto buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
  layout->addWidget(buttons);
  QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  QColor selected;
  QObject::connect(hex, &QLineEdit::textChanged, &dialog, [&](QString value) {
    if (!value.startsWith('#')) value.prepend('#');
    selected = value.size() == 7 ? QColor(value) : QColor();
    buttons->button(QDialogButtonBox::Ok)->setEnabled(selected.isValid());
    preview->setStyleSheet(QString("background:%1; border:1px solid #8794a5; border-radius:5px;")
                            .arg(selected.isValid() ? selected.name() : QStringLiteral("transparent")));
  });
  const QStringList colors = {
    "#000000", "#374151", "#64748b", "#94a3b8", "#cbd5e1", "#e2e8f0", "#f1f5f9", "#ffffff",
    "#991b1b", "#9a3412", "#854d0e", "#006400", "#115e59", "#075985", "#00007f", "#581c87",
    "#dc2626", "#ea580c", "#ca8a04", "#16a34a", "#0d9488", "#007fff", "#2563eb", "#9333ea",
    "#ff0000", "#ff9633", "#ffdd00", "#00cc66", "#22d3ee", "#38bdf8", "#0000ff", "#d946ef",
    "#fca5a5", "#fdba74", "#fde68a", "#86efac", "#99f6e4", "#bae6fd", "#a5b4fc", "#e9a8ff"
  };
  int index = 0;
  for (const auto &color : colors) {
    auto swatch = new QToolButton;
    swatch->setFixedSize(32, 28);
    swatch->setToolTip(color);
    swatch->setAccessibleName(color);
    swatch->setStyleSheet(QString("QToolButton {background:%1; border:1px solid rgba(128,128,128,90); border-radius:5px;}"
                                  "QToolButton:hover, QToolButton:focus {border:2px solid palette(highlight);}").arg(color));
    QObject::connect(swatch, &QToolButton::clicked, hex, [hex, color] { hex->setText(color); });
    palette->addWidget(swatch, index / 8, index % 8);
    ++index;
  }
  QObject::connect(more, &QPushButton::clicked, &dialog, [&] {
    const auto color = QColorDialog::getColor(selected.isValid() ? selected : initial, &dialog);
    if (color.isValid()) hex->setText(color.name());
  });
  hex->setText(initial.name());
  hex->selectAll();
  hex->setFocus();
  buttons->button(QDialogButtonBox::Ok)->setDefault(true);
  return dialog.exec() == QDialog::Accepted ? selected : QColor();
}

bool active(const QString &tool)
{
  const auto group = MainWindow::instance()->getEllipseShapeAction()->actionGroup();
  const auto action = group->findChild<QAction*>(tool);
  return action && action->isEnabled() && action->isChecked();
}

QKeySequence binding(const QString &name, const QString &fallback)
{
  return QKeySequence::fromString(Utilities::getApplicationSettings()->value("canvas/" + name, fallback).toString());
}

QPointF ellipsePoint(ShapeAnnotation *ellipse, QPointF end)
{
  if (active("drawCircle") && !ellipse->getExtents().isEmpty()) {
    const QPointF start = ellipse->getExtents().first();
    QPointF delta = end - start;
    const qreal size = qMax(qAbs(delta.x()), qAbs(delta.y()));
    return start + QPointF(delta.x() < 0 ? -size : size, delta.y() < 0 ? -size : size);
  }
  return end;
}

static bool editable(GraphicsView *view, ShapeAnnotation *shape)
{
  auto model = view->getModelWidget();
  if (!shape || shape->getGraphicsView() != view || shape->isInheritedShape() || view->isVisualizationView()
      || model->isElementMode() || !model->getLibraryTreeItem()->isModelica() || model->getLibraryTreeItem()->isSystemLibrary()
      || dynamic_cast<BitmapAnnotation*>(shape)) return false;
  auto line = dynamic_cast<LineAnnotation*>(shape);
  return !line || line->isLineShape() || line->isConnection();
}

static QList<ShapeAnnotation*> selection(GraphicsView *view)
{
  QList<ShapeAnnotation*> shapes;
  for (auto item : view->scene()->selectedItems()) {
    auto shape = dynamic_cast<ShapeAnnotation*>(item);
    if (!editable(view, shape)) return {};
    shapes.append(shape);
  }
  return shapes;
}

static void change(GraphicsView *view, const QList<ShapeAnnotation*> &shapes, const std::function<void(ShapeAnnotation*)> &edit)
{
  if (shapes.isEmpty()) return;
  auto model = view->getModelWidget();
  model->beginMacro(QObject::tr("Edit graphics"));
  for (auto shape : shapes) {
    const QString before = shape->getOMCShapeAnnotation();
    edit(shape);
    const QString after = shape->getOMCShapeAnnotation();
    if (before == after) continue;
    auto line = dynamic_cast<LineAnnotation*>(shape);
    if (line && line->isConnection()) {
      model->getUndoStack()->push(new UpdateConnectionCommand(line, before, after));
    } else {
      model->getUndoStack()->push(new UpdateShapeCommand(shape, before, after));
    }
  }
  model->updateClassAnnotationIfNeeded();
  model->updateModelText();
  model->endMacro();
  view->viewport()->update();
}

void trimLine(GraphicsView *view, const QPoint &click)
{
  auto line = dynamic_cast<LineAnnotation*>(view->itemAt(click));
  auto hint = [view, click](const QString &text) { QToolTip::showText(view->viewport()->mapToGlobal(click), text, view); };
  if (!editable(view, line) || !line->isLineShape() || line->getSmooth() != StringHandler::SmoothNone) {
    hint(QObject::tr("Choose a straight drawing line. Connections are protected."));
    return;
  }
  QVector<QPointF> points = line->getPoints();
  if (points.size() < 2) return;
  const auto pos = line->mapFromScene(view->mapToScene(click));
  const bool reverse = QLineF(pos, points.last()).length() < QLineF(pos, points.first()).length();
  if (reverse) std::reverse(points.begin(), points.end());
  for (int i = 1; i < points.size(); ++i) {
    const QLineF edge(points.at(i-1), points.at(i));
    qreal best = edge.length();
    QPointF cut;
    bool found = false;
    for (auto shape : view->getShapesList()) {
      auto other = dynamic_cast<LineAnnotation*>(shape);
      if (!other || other == line || !other->isVisible() || !other->isLineShape() || other->getSmooth() != StringHandler::SmoothNone) continue;
      const auto &path = other->getPoints();
      for (int j = 1; j < path.size(); ++j) {
        QPointF hit;
        const QLineF segment(line->mapFromItem(other, path.at(j-1)), line->mapFromItem(other, path.at(j)));
        if (edge.intersects(segment, &hit) == QLineF::BoundedIntersection) {
          const qreal distance = QLineF(edge.p1(), hit).length();
          if (distance > 1e-6 && distance <= best && (i < points.size()-1 || edge.length()-distance > 1e-6)) {
            found = true;
            cut = hit;
            best = distance;
          }
        }
      }
    }
    if (found) {
      points = points.mid(i);
      if (QLineF(cut, points.first()).length() > 1e-6) points.prepend(cut);
      if (reverse) std::reverse(points.begin(), points.end());
      change(view, {line}, [points](ShapeAnnotation *shape) { shape->setPoints(points); });
      return;
    }
  }
  hint(QObject::tr("No crossing with another drawn line."));
}

class InlineEditor : public QPlainTextEdit
{
public:
  InlineEditor(GraphicsView *view, TextAnnotation *text)
    : QPlainTextEdit(view->viewport()), mpView(view), mpText(text)
  {
    setPlainText(StringHandler::unparse(QString("\"%1\"").arg(text->textTemplate())));
    setToolTip(TextAnnotation::labelHelp());
    document()->setModified(false);
    auto rect = view->mapFromScene(text->sceneBoundingRect()).boundingRect();
    rect.setSize(rect.size().expandedTo(QSize(180, 54)).boundedTo(view->viewport()->size()));
    rect.moveLeft(qBound(0, rect.x(), view->viewport()->width() - rect.width()));
    rect.moveTop(qBound(0, rect.y(), view->viewport()->height() - rect.height()));
    setGeometry(rect);
    selectAll();
    show();
    setFocus();
  }

protected:
  void keyPressEvent(QKeyEvent *event) override
  {
    if (event->key() == Qt::Key_Escape) {
      mCancel = true;
      clearFocus();
    } else if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && !(event->modifiers() & Qt::ShiftModifier)) {
      clearFocus();
    } else {
      QPlainTextEdit::keyPressEvent(event);
    }
  }

  void focusOutEvent(QFocusEvent *event) override
  {
    QPlainTextEdit::focusOutEvent(event);
    deleteLater();
    if (!mCancel && mpText && mpText->scene() == mpView->scene() && document()->isModified()) {
      change(mpView, {mpText.data()}, [this](ShapeAnnotation *shape) { shape->setTextString(StringHandler::escapeTextAnnotationString(toPlainText())); });
    }
  }

private:
  GraphicsView *mpView;
  QPointer<TextAnnotation> mpText;
  bool mCancel = false;
};

void editText(GraphicsView *view, TextAnnotation *text)
{
  if (editable(view, text)) new InlineEditor(view, text);
}

static QIcon strokeIcon(const QColor &color, double width, Qt::PenStyle style, bool curved = false)
{
  QPixmap pixmap(48, 48);
  pixmap.setDevicePixelRatio(2);
  pixmap.fill(Qt::transparent);
  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.setPen(QPen(color, width, style, Qt::RoundCap));
  if (curved) {
    QPainterPath path(QPointF(3, 19));
    path.cubicTo(16, 19, 8, 5, 21, 5);
    painter.drawPath(path);
  } else {
    painter.drawLine(2, 12, 22, 12);
  }
  return QIcon(pixmap);
}

void addFormatButtons(GraphicsView *view, QHBoxLayout *layout)
{
  auto button = [layout](const QString &label, const char *group, const QIcon &icon = QIcon()) {
    auto tool = new QToolButton;
    tool->setProperty("formatGroup", group);
    tool->setProperty("kind", "quiet");
    tool->setText(label);
    tool->setAccessibleName(label);
    tool->setToolTip(label);
    tool->setIcon(icon);
    tool->setIconSize(QSize(20, 20));
    tool->setAutoRaise(true);
    tool->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(tool);
    return tool;
  };
  auto menu = [button](const QString &label, const char *group, const QIcon &icon) {
    auto tool = button(label, group, icon);
    auto popup = new QMenu(tool);
    tool->setPopupMode(QToolButton::InstantPopup);
    tool->setMenu(popup);
    return popup;
  };
  const QColor ink("#8295ad");
  QPixmap branchIcon(48, 48);
  branchIcon.setDevicePixelRatio(2);
  branchIcon.fill(Qt::transparent);
  {
    QPainter painter(&branchIcon);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(ink, 2, Qt::SolidLine, Qt::RoundCap));
    painter.drawLine(2, 17, 22, 17);
    painter.drawLine(12, 17, 12, 4);
    painter.drawLine(8, 8, 12, 4);
    painter.drawLine(16, 8, 12, 4);
    painter.setBrush(ink);
    painter.drawEllipse(QPoint(12, 17), 2, 2);
  }
  auto branch = button(QObject::tr("Branch from here"), "branch", QIcon(branchIcon));
  branch->setObjectName("BranchConnection");
  QObject::connect(branch, &QToolButton::clicked, view, &GraphicsView::startConnectionBranch);
  auto colorButton = button(QObject::tr("Color"), "all", QIcon(":/Resources/icons/changeColor.svg"));
  QObject::connect(colorButton, &QToolButton::clicked, view, [view]() {
    const auto shapes = selection(view);
    if (shapes.isEmpty()) return;
    const auto color = selectColor(shapes.first()->getLineColor(), view);
    if (color.isValid()) change(view, selection(view), [color](ShapeAnnotation *s) { s->setLineColor(color); });
  });
  auto width = menu(QObject::tr("Width"), "stroke", strokeIcon(ink, 4, Qt::SolidLine));
  for (double size : {0.1, 0.25, 0.5, 1.0, 1.5, 2.0}) {
    width->addAction(strokeIcon(ink, 1 + 3 * size, Qt::SolidLine), QString::number(size) + " mm", view, [view, size]() {
      change(view, selection(view), [size](ShapeAnnotation *s) { s->setLineThickness(size); });
    });
  }
  auto pattern = menu(QObject::tr("Pattern"), "stroke", QIcon(":/Resources/icons/linestyle.svg"));
  for (auto style : {StringHandler::LineSolid, StringHandler::LineDash, StringHandler::LineDot,
                     StringHandler::LineDashDot, StringHandler::LineDashDotDot}) {
    pattern->addAction(strokeIcon(ink, 1.5, StringHandler::getLinePatternType(style)),
                       StringHandler::getLinePatternString(style).section('.', -1), view, [view, style]() {
      change(view, selection(view), [style](ShapeAnnotation *s) { s->setLinePattern(style); });
    });
  }
  auto route = menu(QObject::tr("Path"), "line", strokeIcon(ink, 2, Qt::SolidLine, true));
  for (auto style : {StringHandler::SmoothNone, StringHandler::SmoothBezier}) {
    route->addAction(strokeIcon(ink, 2, Qt::SolidLine, style == StringHandler::SmoothBezier),
                     style == StringHandler::SmoothNone ? QObject::tr("Straight") : QObject::tr("Bezier"), view, [view, style]() {
      change(view, selection(view), [style](ShapeAnnotation *s) { s->setSmooth(style); });
    });
  }
  QObject::connect(button(QObject::tr("Fill"), "fill", QIcon(":/Resources/icons/fillstyle.svg")), &QToolButton::clicked, view, [view]() {
    const auto shapes = selection(view);
    if (shapes.isEmpty()) return;
    auto color = selectColor(shapes.first()->getFillColor(), view);
    if (color.isValid()) change(view, selection(view), [color](ShapeAnnotation *s) {
      s->setFillColor(color);
      s->setFillPattern(StringHandler::FillSolid);
    });
  });
  for (auto style : {StringHandler::TextStyleBold, StringHandler::TextStyleItalic, StringHandler::TextStyleUnderLine}) {
    auto tool = button(style == StringHandler::TextStyleBold ? "B" : style == StringHandler::TextStyleItalic ? "I" : "U", "text");
    auto font = tool->font();
    font.setBold(style == StringHandler::TextStyleBold);
    font.setItalic(style == StringHandler::TextStyleItalic);
    font.setUnderline(style == StringHandler::TextStyleUnderLine);
    tool->setFont(font);
    QObject::connect(tool, &QToolButton::clicked, view, [view, style]() {
      const auto shapes = selection(view);
      const bool clear = std::all_of(shapes.begin(), shapes.end(), [style](ShapeAnnotation *s) { return s->getTextStyles().contains(style); });
      change(view, shapes, [style, clear](ShapeAnnotation *s) {
        auto styles = s->getTextStyles();
        styles.removeAll(style);
        if (!clear) styles.append(style);
        s->setTextStyles(styles);
      });
    });
  }
  QObject::connect(button(QObject::tr("Font"), "text"), &QToolButton::clicked, view, [view]() {
    const auto shapes = selection(view);
    if (shapes.isEmpty()) return;
    auto first = shapes.first();
    QFont initial(first->getFontName());
    if (first->getFontSize() > 0) initial.setPointSizeF(first->getFontSize());
    const auto styles = first->getTextStyles();
    initial.setBold(styles.contains(StringHandler::TextStyleBold));
    initial.setItalic(styles.contains(StringHandler::TextStyleItalic));
    initial.setUnderline(styles.contains(StringHandler::TextStyleUnderLine));
    bool ok;
    auto font = QFontDialog::getFont(&ok, initial, view);
    if (ok) change(view, selection(view), [font](ShapeAnnotation *s) {
      s->setFontName(font.family());
      s->setFontSize(font.pointSizeF());
      QVector<StringHandler::TextStyle> flags;
      if (font.bold()) flags << StringHandler::TextStyleBold;
      if (font.italic()) flags << StringHandler::TextStyleItalic;
      if (font.underline()) flags << StringHandler::TextStyleUnderLine;
      s->setTextStyles(flags);
    });
  });
  QObject::connect(button(QObject::tr("Auto size"), "text"), &QToolButton::clicked, view, [view]() {
    change(view, selection(view), [](ShapeAnnotation *s) { s->setFontSize(0); });
  });
}

QList<ShapeAnnotation*> formatSelection(GraphicsView *view, QFrame *bar, bool enabled)
{
  auto shapes = enabled ? selection(view) : QList<ShapeAnnotation*>();
  const bool text = std::all_of(shapes.begin(), shapes.end(), [](auto s) { return dynamic_cast<TextAnnotation*>(s); });
  const bool line = std::all_of(shapes.begin(), shapes.end(), [](auto s) { return dynamic_cast<LineAnnotation*>(s); });
  const bool wire = line && shapes.size() == 1 && static_cast<LineAnnotation*>(shapes.first())->isConnection();
  const bool fill = std::none_of(shapes.begin(), shapes.end(), [](auto s) { return dynamic_cast<LineAnnotation*>(s) || dynamic_cast<TextAnnotation*>(s); });
  for (auto tool : bar->findChildren<QToolButton*>(QString(), Qt::FindDirectChildrenOnly)) {
    const QString group = tool->property("formatGroup").toString();
    tool->setVisible(shapes.isEmpty() ? group.isEmpty() : group == "all" || (text && group == "text") ||
                     (wire && group == "branch") || (line && group == "line") || (fill && group == "fill") || (!text && group == "stroke"));
  }
  return shapes;
}

} // namespace CanvasTools
