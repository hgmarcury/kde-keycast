/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "VisualEntryManager.h"

#include <QDateTime>

namespace KDEKeyCast {

bool VisualEntryManager::add(
    QVector<VisualEntry> &visualQueue,
    const QStringList &keys,
    bool combination,
    int linuxKeyCode,
    bool pauseInput,
    bool onlyShortcuts,
    int displayDurationMs) {

    if (pauseInput || keys.isEmpty())
        return false;

    if (onlyShortcuts && !combination)
        return false;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    if (!combination && !visualQueue.isEmpty()) {
        VisualEntry &last = visualQueue.last();

        if (!last.combination && last.keys == keys) {
            last.repeatCount++;
            last.expires = now + displayDurationMs;
            return true;
        }
    }

    VisualEntry entry;

    entry.keys = keys;
    entry.created = now;
    entry.expires = now + displayDurationMs;
    entry.combination = combination;
    entry.repeatCount = 1;
    entry.linuxKeyCode =
        keys.size() == 1 && !combination ? linuxKeyCode : -1;

    visualQueue.append(entry);

    while (visualQueue.size() > 6)
        visualQueue.removeFirst();

    return true;
}

void VisualEntryManager::removeIndividualEntries(
    QVector<VisualEntry> &visualQueue) {
    for (int i = visualQueue.size() - 1; i >= 0; --i) {
        if (!visualQueue[i].combination)
            visualQueue.remove(i);
    }
}

void VisualEntryManager::trim(QVector<VisualEntry> &visualQueue) {
    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    while (!visualQueue.isEmpty() && visualQueue.first().expires <= now)
        visualQueue.removeFirst();
}

bool VisualEntryManager::addKeyboard(
    QVector<VisualEntry> &visualQueue,
    const QStringList &keys,
    bool combination,
    int linuxKeyCode,
    bool pauseInput,
    bool onlyShortcuts,
    int displayDurationMs,
    bool hideKeys) {

    if (!add(visualQueue, keys, combination, linuxKeyCode,
             pauseInput, onlyShortcuts, displayDurationMs)) {
        return false;
    }

    VisualEntry &entry = visualQueue.last();
    entry.keyboardEntry = true;
    entry.maskKeyboard = hideKeys;

    return true;
}

} // namespace KDEKeyCast
