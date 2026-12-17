/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "VisualEntry.h"

#include <QVector>
#include <QStringList>

namespace KDEKeyCast {

class VisualEntryManager {
public:
    static bool add(QVector<VisualEntry> &visualQueue,
                    const QStringList &keys,
                    bool combination,
                    int linuxKeyCode,
                    bool pauseInput,
                    bool onlyShortcuts,
                    int displayDurationMs);

    static void trim(QVector<VisualEntry> &visualQueue);
    static void removeIndividualEntries(QVector<VisualEntry> &visualQueue);

    static bool addKeyboard(QVector<VisualEntry> &visualQueue,
                            const QStringList &keys,
                            bool combination,
                            int linuxKeyCode,
                            bool pauseInput,
                            bool onlyShortcuts,
                            int displayDurationMs,
                            bool hideKeys);
};

} // namespace KDEKeyCast
