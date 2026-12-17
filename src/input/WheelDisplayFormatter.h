/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QString>

namespace KDEKeyCast {

class WheelDisplayFormatter {
public:
  static QString displayName(const QString &axisName, double axisValue,
                             bool shiftPressed, bool compactMode);
};

} // namespace KDEKeyCast
