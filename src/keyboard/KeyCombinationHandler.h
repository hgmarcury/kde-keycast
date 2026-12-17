/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QString>
#include <QStringList>

namespace KDEKeyCast {

class KeyCombinationHandler {
public:
    static void startIfNeeded(bool &active,
                              QStringList &combination,
                              QString &currentKey,
                              const QStringList &modifiers);

    static void setCurrentKey(QStringList &combination,
                              QString &currentKey,
                              const QString &key);

    static QStringList finish(bool &active,
                              QStringList &combination,
                              QString &currentKey);

    static void reset(bool &active,
                      QStringList &combination,
                      QString &currentKey);
};

} // namespace KDEKeyCast
