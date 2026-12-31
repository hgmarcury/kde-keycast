/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "../core/VisualEntry.h"

#include <QFont>
#include <QStringList>
#include <QVector>

#include <functional>

namespace KDEKeyCast {

struct PreparedVisualEntry {
    int index = -1;
    int width = 0;
    QString primary;
    QStringList secondary;
    QStringList keySecondary;
    QStringList visualKeys;
    qreal spotlightScale = 1.0;
};

struct VisibleEntryBuildResult {
    QVector<PreparedVisualEntry> entries;
    int usedWidth = 0;
};

class VisibleEntryBuilder {
public:
    using SecondaryLegendProvider =
        std::function<QStringList(int, const QString &)>;

    static VisibleEntryBuildResult build(
        const QVector<VisualEntry> &visualQueue,
        int availableWidth,
        bool compactMode,
        const QFont &mainFont,
        int minimumBoxWidth,
        int spacing,
        int sideMargin,
        const SecondaryLegendProvider &secondaryLegendProvider);
};

} // namespace KDEKeyCast
