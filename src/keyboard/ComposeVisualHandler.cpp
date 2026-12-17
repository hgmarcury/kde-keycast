/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "ComposeVisualHandler.h"

#include <QDateTime>
#include <QString>

#include <limits>

namespace KDEKeyCast {

int ComposeVisualHandler::findPendingEntry(
    const QVector<VisualEntry> &visualQueue) {

    for (int i = visualQueue.size() - 1; i >= 0; --i) {
        if (visualQueue[i].composePending)
            return i;
    }

    return -1;
}

void ComposeVisualHandler::markPending(
    QVector<VisualEntry> &visualQueue, int index) {

    if (index < 0 || index >= visualQueue.size())
        return;

    visualQueue[index].composePending = true;
    visualQueue[index].expires = std::numeric_limits<qint64>::max();
}

void ComposeVisualHandler::clearPending(
    QVector<VisualEntry> &visualQueue, int index) {

    if (index < 0 || index >= visualQueue.size())
        return;

    visualQueue[index].composePending = false;
}

void ComposeVisualHandler::complete(
    QVector<VisualEntry> &visualQueue,
    int index,
    const ComposeSequence &sequence,
    int displayDurationMs) {

    if (index < 0 || index >= visualQueue.size())
        return;

    VisualEntry &entry = visualQueue[index];

    entry.keys = sequence.keys();
    entry.keySecondaryLegends.clear();

    for (const QStringList &legends : sequence.legends())
        entry.keySecondaryLegends.append(legends.join(QStringLiteral("\n")));

    entry.combination = true;
    entry.repeatCount = 1;
    entry.linuxKeyCode = -1;
    entry.composePending = false;
    entry.created = QDateTime::currentMSecsSinceEpoch();
    entry.expires = entry.created + displayDurationMs;
}

void ComposeVisualHandler::cancel(
    QVector<VisualEntry> &visualQueue,
    int index,
    int displayDurationMs) {

    if (index < 0 || index >= visualQueue.size())
        return;

    VisualEntry &entry = visualQueue[index];

    entry.composePending = false;
    entry.expires =
        QDateTime::currentMSecsSinceEpoch() + displayDurationMs;
}

void ComposeVisualHandler::reset(ComposeSequence &sequence) {
    sequence.clear();
}

} // namespace KDEKeyCast
