/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "StatusIndicatorRenderer.h"

namespace KDEKeyCast {

class StatusIndicatorProvider {
public:
    static QVector<StatusIndicator> collect(
        bool hideKeys,
        bool pauseInput,
        bool clickThrough,
        bool alwaysOnTop,
        bool onlyShortcuts,
        bool xkbReady,
        bool capsLock,
        bool numLock,
        bool scrollLock);
};

} // namespace KDEKeyCast
