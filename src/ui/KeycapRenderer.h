/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QString>
#include <QStringList>
#include <QtGlobal>

class QFont;
class QPainter;
class QRectF;

namespace KDEKeyCast {

class KeycapRenderer {
public:
  static void paint(QPainter &painter, const QRectF &rect,
                    const QString &text, const QStringList &legends,
                    bool combinationCap, bool lightMode, qreal lift,
                    const QFont &mainFont);
};

} // namespace KDEKeyCast
