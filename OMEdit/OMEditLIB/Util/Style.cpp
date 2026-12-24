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
 * @author bakemocho <bake@seimei.do>
 */

#include "Style.h"

#include <QApplication>

/*!
 * \brief Style::isDarkMode
 * \return true when OMEdit was started with --DarkMode=true.
 */
bool Style::isDarkMode()
{
  return qApp->property("omeditDarkMode").toBool();
}

/*!
 * \brief Style::pick
 * Returns the color for the current mode.
 */
QColor Style::pick(const QColor &lightColor, const QColor &darkColor)
{
  return isDarkMode() ? darkColor : lightColor;
}

/*!
 * \brief Style::windowColor
 * Application background behind panels.
 */
QColor Style::windowColor()
{
  return pick(QColor("#f3f5f8"), QColor("#1b1e24"));
}

/*!
 * \brief Style::surfaceColor
 * Panels, lists, editors and inputs.
 */
QColor Style::surfaceColor()
{
  return pick(QColor("#ffffff"), QColor("#23272f"));
}

/*!
 * \brief Style::surfaceRaisedColor
 * Toolbars, headers and cards on top of a panel.
 */
QColor Style::surfaceRaisedColor()
{
  return pick(QColor("#fafbfc"), QColor("#2b303a"));
}

/*!
 * \brief Style::hoverColor
 * Background of a hovered control.
 */
QColor Style::hoverColor()
{
  return pick(QColor("#e9eef6"), QColor("#333a46"));
}

/*!
 * \brief Style::pressedColor
 * Background of a pressed or checked control.
 */
QColor Style::pressedColor()
{
  return pick(QColor("#dbe4f1"), QColor("#3d4655"));
}

/*!
 * \brief Style::borderColor
 * Hairline between panels and around inputs.
 */
QColor Style::borderColor()
{
  return pick(QColor("#d8dee8"), QColor("#3a414d"));
}

/*!
 * \brief Style::borderStrongColor
 * Outline of check boxes and focused areas.
 */
QColor Style::borderStrongColor()
{
  return pick(QColor("#b4bfce"), QColor("#566072"));
}

/*!
 * \brief Style::textColor
 * Primary text.
 */
QColor Style::textColor()
{
  return pick(QColor("#1c2430"), QColor("#e6eaf0"));
}

/*!
 * \brief Style::textMutedColor
 * Secondary text and captions.
 */
QColor Style::textMutedColor()
{
  return pick(QColor("#5b6778"), QColor("#a3adbb"));
}

/*!
 * \brief Style::textDisabledColor
 * Disabled text.
 */
QColor Style::textDisabledColor()
{
  return pick(QColor("#98a3b3"), QColor("#6b7585"));
}

/*!
 * \brief Style::accentColor
 * Primary action, selection and focus.
 */
QColor Style::accentColor()
{
  return pick(QColor("#1769e0"), QColor("#5aa2ff"));
}

/*!
 * \brief Style::accentHoverColor
 * Hovered primary action.
 */
QColor Style::accentHoverColor()
{
  return pick(QColor("#0f57c0"), QColor("#7ab5ff"));
}

/*!
 * \brief Style::accentSoftColor
 * Selected row or active tab background.
 */
QColor Style::accentSoftColor()
{
  return pick(QColor("#e1edff"), QColor("#24385a"));
}

/*!
 * \brief Style::onAccentColor
 * Text on an accent background.
 */
QColor Style::onAccentColor()
{
  return pick(QColor("#ffffff"), QColor("#0f1720"));
}

/*!
 * \brief Style::successColor
 * Success state and the run action.
 */
QColor Style::successColor()
{
  return pick(QColor("#1a7f45"), QColor("#4fc27d"));
}

/*!
 * \brief Style::warningColor
 * Warning state.
 */
QColor Style::warningColor()
{
  return pick(QColor("#9a6200"), QColor("#f0b849"));
}

/*!
 * \brief Style::dangerColor
 * Error state and destructive action.
 */
QColor Style::dangerColor()
{
  return pick(QColor("#c42b34"), QColor("#ff7b80"));
}

/*!
 * \brief Style::resolveTokens
 * Replaces the design tokens of a style sheet, e.g., @accent@, with the colors of the current mode.\n
 * @icon-suffix@ becomes "-dark" in dark mode and is empty in light mode. It selects the variant of the
 * ui-*.svg icons, e.g., ui-check@icon-suffix@.svg.
 * \param styleSheet
 * \return the style sheet that Qt can parse.
 */
QString Style::resolveTokens(const QString &styleSheet)
{
  const QList<QPair<QString, QColor> > tokens = {
    {"@window@", windowColor()},
    {"@surface@", surfaceColor()},
    {"@surfaceRaised@", surfaceRaisedColor()},
    {"@hover@", hoverColor()},
    {"@pressed@", pressedColor()},
    {"@border@", borderColor()},
    {"@borderStrong@", borderStrongColor()},
    {"@text@", textColor()},
    {"@textMuted@", textMutedColor()},
    {"@textDisabled@", textDisabledColor()},
    {"@accent@", accentColor()},
    {"@accentHover@", accentHoverColor()},
    {"@accentSoft@", accentSoftColor()},
    {"@onAccent@", onAccentColor()},
    {"@success@", successColor()},
    {"@warning@", warningColor()},
    {"@danger@", dangerColor()}
  };
  QString resolved = styleSheet;
  for (const QPair<QString, QColor> &token : tokens) {
    resolved.replace(token.first, token.second.name());
  }
  resolved.replace("@icon-suffix@", isDarkMode() ? "-dark" : "");
  return resolved;
}

namespace {
  /*!
   * \brief tokenPalette
   * Builds the application palette from the design tokens of the current mode.
   * The style sheet covers most widgets; the palette reaches the rest, e.g., item delegates and custom painting.
   * \return
   */
  QPalette tokenPalette()
  {
    QPalette palette;
    palette.setColor(QPalette::Window, Style::windowColor());
    palette.setColor(QPalette::WindowText, Style::textColor());
    palette.setColor(QPalette::Base, Style::surfaceColor());
    palette.setColor(QPalette::AlternateBase, Style::surfaceRaisedColor());
    palette.setColor(QPalette::Text, Style::textColor());
    palette.setColor(QPalette::PlaceholderText, Style::textMutedColor());
    palette.setColor(QPalette::Button, Style::surfaceRaisedColor());
    palette.setColor(QPalette::ButtonText, Style::textColor());
    palette.setColor(QPalette::BrightText, Style::onAccentColor());
    palette.setColor(QPalette::Highlight, Style::accentColor());
    palette.setColor(QPalette::HighlightedText, Style::onAccentColor());
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    palette.setColor(QPalette::Accent, Style::accentColor());
#endif // #if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    palette.setColor(QPalette::ToolTipBase, Style::surfaceRaisedColor());
    palette.setColor(QPalette::ToolTipText, Style::textColor());
    palette.setColor(QPalette::Link, Style::accentColor());
    palette.setColor(QPalette::LinkVisited, Style::pick(QColor("#7a3fb8"), QColor("#c792f5")));
    // bevels, and the empty area of a QMdiArea (Dark)
    palette.setColor(QPalette::Light, Style::pick(Qt::white, QColor("#566072")));
    palette.setColor(QPalette::Midlight, Style::hoverColor());
    palette.setColor(QPalette::Mid, Style::borderColor());
    palette.setColor(QPalette::Dark, Style::pick(QColor("#b4bfce"), QColor("#14171c")));
    palette.setColor(QPalette::Shadow, Style::pick(QColor("#5b6778"), Qt::black));
    // disabled
    palette.setColor(QPalette::Disabled, QPalette::WindowText, Style::textDisabledColor());
    palette.setColor(QPalette::Disabled, QPalette::Base, Style::windowColor());
    palette.setColor(QPalette::Disabled, QPalette::Text, Style::textDisabledColor());
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, Style::textDisabledColor());
    palette.setColor(QPalette::Disabled, QPalette::Highlight, Style::pressedColor());
    palette.setColor(QPalette::Disabled, QPalette::HighlightedText, Style::textDisabledColor());
    return palette;
  }
}

/*!
 * \brief Style::lightPalette
 * The light palette, built from the design tokens. Call it in light mode only.
 */
QPalette Style::lightPalette()
{
  return tokenPalette();
}

/*!
 * \brief Style::darkPalette
 * The dark palette, built from the design tokens. Call it in dark mode only.
 */
QPalette Style::darkPalette()
{
  return tokenPalette();
}

/*!
 * \brief Style::completerToolTipPenColor
 * Frame of the completer tool tip.
 */
QColor Style::completerToolTipPenColor()
{
  return borderStrongColor();
}

/*!
 * \brief Style::completerToolTipBrushColor
 * Background of the completer tool tip.
 */
QColor Style::completerToolTipBrushColor()
{
  return surfaceRaisedColor();
}

/*!
 * \brief Style::lineNumberAreaBackgroundColor
 * Background of the line number area.
 */
QColor Style::lineNumberAreaBackgroundColor()
{
  return surfaceRaisedColor();
}

/*!
 * \brief Style::lineNumberColor
 * Line numbers and folding markers.
 */
QColor Style::lineNumberColor()
{
  return textMutedColor();
}

/*!
 * \brief Style::currentLineNumberColor
 * Line number of the line that holds the cursor.
 */
QColor Style::currentLineNumberColor()
{
  return textColor();
}

/*!
 * \brief Style::currentLineHighlightColor
 * Background of the line that holds the cursor.
 */
QColor Style::currentLineHighlightColor()
{
  return pick(QColor("#eef4fd"), QColor("#2b323d"));
}

/*!
 * \brief Style::gitAddedLineColor
 * Marker of a line that is added since the last Git commit.
 */
QColor Style::gitAddedLineColor()
{
  return pick(QColor(45, 164, 78), QColor(63, 185, 80));
}

/*!
 * \brief Style::gitModifiedLineColor
 * Marker of a line that is changed since the last Git commit.
 */
QColor Style::gitModifiedLineColor()
{
  return pick(QColor(9, 105, 218), QColor(56, 139, 253));
}

/*!
 * \brief Style::gitDeletedLineColor
 * Marker of lines that are deleted since the last Git commit.
 */
QColor Style::gitDeletedLineColor()
{
  return pick(QColor(207, 34, 46), QColor(248, 81, 73));
}

/*!
 * \brief Style::readOnlyEditorStyleSheet
 * Gray background that makes a read-only editor look disabled.
 */
QString Style::readOnlyEditorStyleSheet()
{
  return resolveTokens("QPlainTextEdit[readOnly=\"true\"] { background-color: @window@; }");
}

/*!
 * \brief Style::infoBarBackgroundColor
 * Background of the info bars shown above an editor.
 */
QColor Style::infoBarBackgroundColor()
{
  return accentSoftColor();
}

/*!
 * \brief Style::infoBarTextColor
 * Text of the info bars shown above an editor.
 */
QColor Style::infoBarTextColor()
{
  return textColor();
}

/*!
 * \brief Style::warningBackgroundColor
 * Background of an inline warning, e.g., below an input field.
 */
QColor Style::warningBackgroundColor()
{
  return pick(QColor(255, 243, 205), QColor(51, 39, 1));
}

/*!
 * \brief Style::warningTextColor
 * Text of an inline warning.
 */
QColor Style::warningTextColor()
{
  return pick(QColor(102, 77, 3), QColor(255, 218, 106));
}

/*!
 * \brief Style::messagesCommandColor
 * Color of an echoed command in a messages/output window.\n
 * The other message colors are user configurable via the Messages options page.
 * \return
 */
QColor Style::messagesCommandColor()
{
  return accentColor();
}

/*!
 * \brief Style::readOnlyViewBackgroundColor
 * Area around the extent of a system library class, an element mode or a visualization view.
 */
QColor Style::readOnlyViewBackgroundColor()
{
  return pick(Qt::white, QColor("#dcdfe4"));
}

/*!
 * \brief Style::iconViewBackgroundColor
 * Area around the extent in the Icon View. It is only half dark in dark mode because icons may reach outside the extent and
 * the black lines of Modelica graphics must stay visible.
 */
QColor Style::iconViewBackgroundColor()
{
  return pick(QColor("#e1ecf7"), QColor("#6b7686"));
}

/*!
 * \brief Style::diagramViewBackgroundColor
 * Area around the extent in the Diagram View. Light in dark mode for the same reason as the Icon View.
 */
QColor Style::diagramViewBackgroundColor()
{
  return pick(QColor("#e9edf3"), QColor("#c9ced6"));
}

/*!
 * \brief Style::documentationPageBackgroundColor
 * Background of the documentation page; equals the palette Base color.
 */
QColor Style::documentationPageBackgroundColor()
{
  return surfaceColor();
}

/*!
 * \brief Style::documentationPageTextColor
 * Text of the documentation page; equals the palette Text color.
 */
QColor Style::documentationPageTextColor()
{
  return textColor();
}

/*!
 * \brief Style::welcomePageMainFrameStyleSheet
 * Style sheet of the welcome page frame.
 */
QString Style::welcomePageMainFrameStyleSheet()
{
  return resolveTokens("QFrame{color: @textMuted@;}");
}

/*!
 * \brief Style::welcomePagePanelStyleSheet
 * Style sheet of the welcome page panels (recent files, recent models, news).
 */
QString Style::welcomePagePanelStyleSheet()
{
  return resolveTokens("QFrame{background-color: @surface@;}");
}
