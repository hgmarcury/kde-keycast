/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

class QWidget;

namespace KDEKeyCast {

class WindowGeometryHelper {
public:
  static void applyCompactMode(QWidget &window, bool compactMode);
};

} // namespace KDEKeyCast
