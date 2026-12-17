/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "MouseWheelHandler.h"

#include <QDateTime>

namespace KDEKeyCast {

bool MouseWheelHandler::handle(
    QVector<VisualEntry> &visualQueue,
    const QStringList &modifiers,
    const QString &label,
    int displayDurationMs) {

    if (modifiers.isEmpty())
        return false;

    QStringList keys = modifiers;
    keys.append(label);

    for (int i = visualQueue.size() - 1; i >= 0; --i) {
        VisualEntry &entry = visualQueue[i];

        if (!entry.combination ||
            entry.keys.size() != keys.size() ||
            entry.keys.mid(0, modifiers.size()) != modifiers) {
            continue;
        }

        const QString oldWheel = entry.keys.last();

        const bool oldIsWheel =
            oldWheel.startsWith(QStringLiteral("Wheel ")) ||
            oldWheel.startsWith(QStringLiteral("◎"));

        if (!oldIsWheel)
            continue;

        if (oldWheel == label) {
            entry.repeatCount++;
            entry.expires =
                QDateTime::currentMSecsSinceEpoch() + displayDurationMs;
            return true;
        }

        entry.keys[entry.keys.size() - 1] = label;
        entry.repeatCount = 1;
        entry.created = QDateTime::currentMSecsSinceEpoch();
        entry.expires = entry.created + displayDurationMs;
        return true;
    }

    VisualEntry entry;
    entry.keys = keys;
    entry.created = QDateTime::currentMSecsSinceEpoch();
    entry.expires = entry.created + displayDurationMs;
    entry.combination = true;
    entry.repeatCount = 1;
    entry.linuxKeyCode = -1;

    visualQueue.append(entry);

    while (visualQueue.size() > 6)
        visualQueue.removeFirst();

    return true;
}

} // namespace KDEKeyCast
