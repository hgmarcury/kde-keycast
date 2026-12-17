/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <functional>

#include <QtGlobal>

class QMenu;
class QWidgetAction;

namespace KDEKeyCast {

class DisplayDurationControl {
public:
  static QWidgetAction *createAction(
      QMenu &menu, qint64 initialDurationMs, bool lightMode,
      const std::function<void(qint64)> &onDurationChanged);
};

} // namespace KDEKeyCast
