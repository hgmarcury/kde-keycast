/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "StatusIndicatorRenderer.h"

#include <QColor>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPolygonF>
#include <QRectF>
#include <QSize>

namespace KDEKeyCast {

void StatusIndicatorRenderer::paint(
    QPainter &p, const QSize &areaSize,
    const QVector<StatusIndicator> &items) {

  if (items.isEmpty())
    return;

  p.save();

  p.setRenderHint(QPainter::Antialiasing, true);

  const int size = 18;
  const int spacing = 5;
  const int rightMargin = 33;
  const int topMargin = 5;

  const QColor background(32, 34, 40, 175);
  const QColor border(255, 255, 255, 48);
  const QColor shadow(0, 0, 0, 85);
  const QColor iconColor(248, 249, 251, 238);

  const int totalWidth = items.size() * size + (items.size() - 1) * spacing;

  int x = areaSize.width() - rightMargin - totalWidth;

  auto drawIcon = [&](QPainter &painter, const QRectF &rect,
                      StatusIndicator icon) {
    const QPointF c = rect.center();

    QPen pen(iconColor, 1.35, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);

    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);

    switch (icon) {

    case StatusIndicator::HideKeys: {
      // Candado
      const QRectF body(c.x() - 4.0, c.y() - 0.5, 8.0, 6.5);

      painter.drawRoundedRect(body, 1.5, 1.5);

      QPainterPath shackle;
      shackle.moveTo(c.x() - 3.0, c.y() - 0.5);
      shackle.lineTo(c.x() - 3.0, c.y() - 2.5);
      shackle.cubicTo(c.x() - 3.0, c.y() - 5.5, c.x() + 3.0, c.y() - 5.5,
                      c.x() + 3.0, c.y() - 2.5);
      shackle.lineTo(c.x() + 3.0, c.y() - 0.5);

      painter.drawPath(shackle);
      break;
    }

    case StatusIndicator::Pause:
      painter.drawRoundedRect(QRectF(c.x() - 3.8, c.y() - 5.0, 2.4, 10.0),
                              1.0, 1.0);
      painter.drawRoundedRect(QRectF(c.x() + 1.4, c.y() - 5.0, 2.4, 10.0),
                              1.0, 1.0);
      break;

    case StatusIndicator::ClickThrough: {
      // Ratón
      const QRectF mouse(c.x() - 4.0, c.y() - 5.5, 8.0, 11.0);

      painter.drawRoundedRect(mouse, 3.5, 3.5);
      painter.drawLine(QPointF(c.x(), c.y() - 5.0),
                       QPointF(c.x(), c.y() + 5.0));
      painter.drawLine(QPointF(c.x(), c.y() - 2.5),
                       QPointF(c.x(), c.y() - 0.5));
      break;
    }

    case StatusIndicator::AlwaysOnTop: {
      // Pin
      QPolygonF pin;
      pin << QPointF(c.x(), c.y() - 5.0) << QPointF(c.x() + 3.2, c.y() - 1.5)
          << QPointF(c.x() + 1.2, c.y() + 0.5)
          << QPointF(c.x() + 1.2, c.y() + 3.0)
          << QPointF(c.x() - 1.2, c.y() + 3.0)
          << QPointF(c.x() - 1.2, c.y() + 0.5)
          << QPointF(c.x() - 3.2, c.y() - 1.5);

      painter.drawPolygon(pin);

      painter.drawLine(QPointF(c.x(), c.y() + 3.0),
                       QPointF(c.x(), c.y() + 5.5));
      break;
    }

    case StatusIndicator::OnlyShortcuts: {
      // Rayo
      QPolygonF bolt;
      bolt << QPointF(c.x() + 1.5, c.y() - 6.0)
           << QPointF(c.x() - 2.5, c.y() - 0.5) << QPointF(c.x(), c.y() - 0.5)
           << QPointF(c.x() - 1.5, c.y() + 6.0)
           << QPointF(c.x() + 2.5, c.y() + 0.5)
           << QPointF(c.x(), c.y() + 0.5);

      painter.drawPolygon(bolt);
      break;
    }

    case StatusIndicator::CapsLock: {
      // Bloq Mayús
      painter.drawRoundedRect(QRectF(c.x() - 5.0, c.y() + 0.5, 10.0, 4.5),
                              1.0, 1.0);

      painter.drawLine(QPointF(c.x(), c.y() + 0.5),
                       QPointF(c.x(), c.y() - 5.0));

      painter.drawLine(QPointF(c.x(), c.y() - 5.0),
                       QPointF(c.x() - 2.5, c.y() - 2.5));
      painter.drawLine(QPointF(c.x(), c.y() - 5.0),
                       QPointF(c.x() + 2.5, c.y() - 2.5));
      break;
    }

    case StatusIndicator::NumLock: {
      // Pequeño teclado numérico
      const qreal cell = 2.2;
      const qreal gap = 1.0;
      const qreal total = cell * 3 + gap * 2;
      const qreal startX = c.x() - total / 2.0;
      const qreal startY = c.y() - total / 2.0;

      for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 3; ++col) {
          painter.drawRoundedRect(QRectF(startX + col * (cell + gap),
                                         startY + row * (cell + gap), cell,
                                         cell),
                                  0.5, 0.5);
        }
      }
      break;
    }

    case StatusIndicator::ScrollLock: {
      // Bloq Despl
      painter.drawLine(QPointF(c.x(), c.y() - 5.5),
                       QPointF(c.x(), c.y() + 5.5));

      painter.drawLine(QPointF(c.x(), c.y() - 5.5),
                       QPointF(c.x() - 2.3, c.y() - 3.0));

      painter.drawLine(QPointF(c.x(), c.y() - 5.5),
                       QPointF(c.x() + 2.3, c.y() - 3.0));

      painter.drawLine(QPointF(c.x(), c.y() + 5.5),
                       QPointF(c.x() - 2.3, c.y() + 3.0));

      painter.drawLine(QPointF(c.x(), c.y() + 5.5),
                       QPointF(c.x() + 2.3, c.y() + 3.0));
      break;
    }
    }
  };

  for (const StatusIndicator icon : items) {

    const QRectF rect(x, topMargin, size, size);

    // Sombra
    p.setPen(Qt::NoPen);
    p.setBrush(shadow);
    p.drawRoundedRect(rect.adjusted(0, 1, 0, 2), 7, 7);

    // Fondo fijo para ambos modos
    p.setBrush(background);
    p.drawRoundedRect(rect, 7, 7);

    // Borde fijo
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(border, 1.0));
    p.drawRoundedRect(rect.adjusted(0.5, 0.5, -0.5, -0.5), 6.5, 6.5);

    // Icono
    drawIcon(p, rect.adjusted(2.0, 2.0, -2.0, -2.0), icon);

    x += size + spacing;
  }

  p.restore();
}

} // namespace KDEKeyCast
