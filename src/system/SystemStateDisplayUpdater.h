/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "SystemState.h"
#include "../core/VisualEntry.h"

#include <QVector>

namespace KDEKeyCast {

class SystemStateDisplayUpdater {
public:
    static void update(const SystemState &state,
                       QVector<VisualEntry> &visualQueue);
};

} // namespace KDEKeyCast
