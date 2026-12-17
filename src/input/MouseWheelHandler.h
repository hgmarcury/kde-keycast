/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "../core/VisualEntry.h"

#include <QStringList>
#include <QVector>

namespace KDEKeyCast {

class MouseWheelHandler {
public:
    static bool handle(QVector<VisualEntry> &visualQueue,
                       const QStringList &modifiers,
                       const QString &label,
                       int displayDurationMs);
};

} // namespace KDEKeyCast
