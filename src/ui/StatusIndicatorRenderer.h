/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QVector>

class QPainter;
class QSize;

namespace KDEKeyCast {

enum class StatusIndicator {
  HideKeys,
  Pause,
  ClickThrough,
  AlwaysOnTop,
  OnlyShortcuts,
  CapsLock,
  NumLock,
  ScrollLock
};

class StatusIndicatorRenderer {
public:
  static void paint(QPainter &painter, const QSize &areaSize,
                    const QVector<StatusIndicator> &indicators);
};

} // namespace KDEKeyCast
