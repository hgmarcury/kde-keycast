/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "ComposeSequence.h"
#include "../core/VisualEntry.h"

#include <QVector>

namespace KDEKeyCast {

class ComposeVisualHandler {
public:
    static int findPendingEntry(const QVector<VisualEntry> &visualQueue);

    static void markPending(QVector<VisualEntry> &visualQueue, int index);
    static void clearPending(QVector<VisualEntry> &visualQueue, int index);

    static void complete(QVector<VisualEntry> &visualQueue,
                         int index,
                         const ComposeSequence &sequence,
                         int displayDurationMs);

    static void cancel(QVector<VisualEntry> &visualQueue,
                       int index,
                       int displayDurationMs);

    static void reset(ComposeSequence &sequence);
};

} // namespace KDEKeyCast
