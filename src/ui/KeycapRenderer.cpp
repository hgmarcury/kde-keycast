/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "KeycapRenderer.h"

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QFontMetrics>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>
#include <QRectF>

namespace KDEKeyCast {

void KeycapRenderer::paint(QPainter &p, const QRectF &rect,
                           const QString &text, const QStringList &legends,
                           bool combinationCap, bool lightMode, qreal lift,
                           const QFont &mainFont) {
  QRectF keyRect = rect;
  keyRect.translate(0, -lift);

  const QColor deepShadow(0, 0, 0, 90);
  const QColor shadowColor(0, 0, 0, 190);

  const QColor keyTop =
      lightMode ? QColor(255, 255, 255, 255) : QColor(64, 66, 72, 255);

  const QColor keyMiddle =
      lightMode ? QColor(242, 243, 245, 255) : QColor(43, 46, 52, 255);

  const QColor keyBottom =
      lightMode ? QColor(224, 226, 230, 255) : QColor(23, 25, 30, 255);

  const QColor edge =
      lightMode ? QColor(0, 0, 0, 55) : QColor(255, 255, 255, 68);

  const QColor edgeBottom =
      lightMode ? QColor(0, 0, 0, 105) : QColor(0, 0, 0, 150);

  const QColor highlight =
      lightMode ? QColor(255, 255, 255, 150) : QColor(255, 255, 255, 34);

  const QColor textColor =
      lightMode ? QColor(28, 30, 34, 255) : QColor(250, 250, 252, 255);

  const QColor secondaryColor =
      lightMode ? QColor(75, 78, 84, 185) : QColor(205, 207, 212, 185);

  const QColor combinationBorder =
      lightMode ? QColor(0, 0, 0, 65) : QColor(255, 255, 255, 88);

  /*
   * Sombra profunda.
   */
  const QRectF deepRect = keyRect.adjusted(0, 5, 0, 7);

  p.setPen(Qt::NoPen);
  p.setBrush(deepShadow);
  p.drawRoundedRect(deepRect, 10, 10);

  /*
   * Sombra principal.
   */
  const QRectF shadowRect = keyRect.adjusted(0, 3, 0, 5);

  p.setBrush(shadowColor);
  p.drawRoundedRect(shadowRect, 10, 10);

  /*
   * Cuerpo 3D.
   */
  QLinearGradient gradient(keyRect.topLeft(), keyRect.bottomLeft());

  gradient.setColorAt(0.0, keyTop);
  gradient.setColorAt(0.48, keyMiddle);
  gradient.setColorAt(1.0, keyBottom);

  p.setBrush(gradient);
  p.setPen(Qt::NoPen);
  p.drawRoundedRect(keyRect, 10, 10);

  /*
   * Borde.
   */
  const QColor borderColor = combinationCap ? combinationBorder : edge;

  p.setBrush(Qt::NoBrush);
  p.setPen(QPen(borderColor, 1.0));
  p.drawRoundedRect(keyRect.adjusted(0.5, 0.5, -0.5, -0.5), 10, 10);

  /*
   * Línea superior.
   */
  p.setPen(QPen(highlight, 1.0));
  p.drawLine(keyRect.left() + 8, keyRect.top() + 2,
             keyRect.right() - 8, keyRect.top() + 2);

  /*
   * Borde inferior.
   */
  p.setPen(QPen(edgeBottom, 1.0));
  p.drawLine(keyRect.left() + 7, keyRect.bottom() - 1,
             keyRect.right() - 7, keyRect.bottom() - 1);

  /*
   * Serigrafía secundaria.
   */
  if (!legends.isEmpty()) {
    QFont legendFont = QApplication::font();

    legendFont.setPixelSize(12);
    legendFont.setBold(true);

    p.setFont(legendFont);
    p.setPen(secondaryColor);

    QFontMetrics legendMetrics(legendFont);

    const int legendCount = qMin(2, legends.size());

    const int rightMargin = 7;
    const int topMargin = 4;
    const int lineSpacing = 1;

    const int lineHeight = legendMetrics.height();

    for (int i = 0; i < legendCount; ++i) {
      const QString &legend = legends.at(i);

      const int textWidth = legendMetrics.horizontalAdvance(legend);

      const QRectF legendRect(
          keyRect.right() - rightMargin - textWidth,
          keyRect.top() + topMargin + i * (lineHeight + lineSpacing),
          textWidth, lineHeight);

      p.drawText(legendRect, Qt::AlignRight | Qt::AlignTop, legend);
    }
  }

  /*
   * Leyenda principal.
   */
  p.setFont(mainFont);
  p.setPen(textColor);

  QRectF primaryRect = keyRect;

  if (!legends.isEmpty())
    primaryRect.adjust(0, 3, 0, 2);

  p.drawText(primaryRect, Qt::AlignCenter, text);
}

} // namespace KDEKeyCast
