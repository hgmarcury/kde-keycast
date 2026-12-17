/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QString>

namespace KDEKeyCast {

class KeyDisplayFormatter
{
public:
    static bool isModifier(const QString &key);
    static bool isShiftOnlyTextKey(const QString &visualName);
    static QString displayName(const QString &name);
    static QString compactDisplayName(const QString &name);
    static QString translatedDisplayName(const QString &name);
};

} // namespace KDEKeyCast
