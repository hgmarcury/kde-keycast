/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QSet>
#include <QStringList>

namespace KDEKeyCast {

class ModifierKeyHelper {
public:
  static QStringList currentModifierNames(const QSet<QString> &pressedModifiers);
  static bool hasNonShiftModifier(const QSet<QString> &pressedModifiers);
};

} // namespace KDEKeyCast
