/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "CloseButtonRenderer.h"

#include <QColor>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QRectF>

namespace KDEKeyCast {

void CloseButtonRenderer::paint(QPainter &p, const QRectF &rect) {
  const QColor background(32, 34, 40, 175);
  const QColor border(255, 255, 255, 48);
  const QColor shadow(0, 0, 0, 85);
  const QColor iconColor(248, 249, 251, 238);

  p.save();

  p.setRenderHint(QPainter::Antialiasing, true);

  p.setPen(Qt::NoPen);
  p.setBrush(shadow);

  p.drawRoundedRect(rect.adjusted(0, 1, 0, 2), 7, 7);

  p.setBrush(background);

  p.drawRoundedRect(rect, 7, 7);

  p.setBrush(Qt::NoBrush);
  p.setPen(QPen(border, 1.0));

  p.drawRoundedRect(rect.adjusted(0.5, 0.5, -0.5, -0.5), 6.5, 6.5);

  const QPointF center = rect.center();

  p.setPen(QPen(iconColor, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));

  p.drawLine(QPointF(center.x() - 3.5, center.y() - 3.5),
             QPointF(center.x() + 3.5, center.y() + 3.5));

  p.drawLine(QPointF(center.x() + 3.5, center.y() - 3.5),
             QPointF(center.x() - 3.5, center.y() + 3.5));

  p.restore();
}

} // namespace KDEKeyCast
