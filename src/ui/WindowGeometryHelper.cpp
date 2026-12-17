/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "WindowGeometryHelper.h"

#include <QRect>
#include <QWidget>

namespace KDEKeyCast {

void WindowGeometryHelper::applyCompactMode(QWidget &window,
                                            bool compactMode) {
  const int newWidth = compactMode ? 300 : 400;

  const QRect oldGeometry = window.geometry();
  const int centerX = oldGeometry.left() + oldGeometry.width() / 2;

  window.setFixedWidth(newWidth);
  window.move(centerX - newWidth / 2, oldGeometry.top());
}

} // namespace KDEKeyCast
