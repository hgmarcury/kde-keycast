/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "WheelDisplayFormatter.h"

#include <QtGlobal>

namespace KDEKeyCast {

QString WheelDisplayFormatter::displayName(const QString &axisName,
                                           double axisValue,
                                           bool shiftPressed,
                                           bool compactMode) {
  if (axisName.isEmpty() || qFuzzyIsNull(axisValue))
    return {};

  if (axisName == QStringLiteral("VERTICAL_SCROLL")) {

    if (shiftPressed) {
      return axisValue < 0.0
                 ? (compactMode ? QStringLiteral("◎←")
                                : QStringLiteral("Wheel ←"))
                 : (compactMode ? QStringLiteral("◎→")
                                : QStringLiteral("Wheel →"));
    }

    return axisValue < 0.0
               ? (compactMode ? QStringLiteral("◎↑")
                              : QStringLiteral("Wheel ↑"))
               : (compactMode ? QStringLiteral("◎↓")
                              : QStringLiteral("Wheel ↓"));
  }

  if (axisName == QStringLiteral("HORIZONTAL_SCROLL")) {
    return axisValue < 0.0
               ? (compactMode ? QStringLiteral("◎←")
                              : QStringLiteral("Wheel ←"))
               : (compactMode ? QStringLiteral("◎→")
                              : QStringLiteral("Wheel →"));
  }

  return {};
}

} // namespace KDEKeyCast
