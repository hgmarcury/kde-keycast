/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

class QPainter;
class QRectF;

namespace KDEKeyCast {

class CloseButtonRenderer {
public:
  static void paint(QPainter &painter, const QRectF &rect);
};

} // namespace KDEKeyCast
