/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "ModifierKeyHelper.h"

namespace KDEKeyCast {

QStringList ModifierKeyHelper::currentModifierNames(
    const QSet<QString> &pressedModifiers) {
  QStringList result;

  if (pressedModifiers.contains(QStringLiteral("KEY_LEFTCTRL")) ||
      pressedModifiers.contains(QStringLiteral("KEY_RIGHTCTRL"))) {
    result.append(QStringLiteral("Ctrl"));
  }

  if (pressedModifiers.contains(QStringLiteral("KEY_LEFTALT"))) {
    result.append(QStringLiteral("Alt"));
  }

  if (pressedModifiers.contains(QStringLiteral("KEY_RIGHTALT"))) {
    result.append(QStringLiteral("AltGr"));
  }

  if (pressedModifiers.contains(QStringLiteral("KEY_LEFTSHIFT")) ||
      pressedModifiers.contains(QStringLiteral("KEY_RIGHTSHIFT"))) {
    result.append(QStringLiteral("Shift"));
  }

  if (pressedModifiers.contains(QStringLiteral("KEY_LEFTMETA")) ||
      pressedModifiers.contains(QStringLiteral("KEY_RIGHTMETA"))) {
    result.append(QStringLiteral("Meta"));
  }

  return result;
}

bool ModifierKeyHelper::hasNonShiftModifier(
    const QSet<QString> &pressedModifiers) {
  return pressedModifiers.contains(QStringLiteral("KEY_LEFTCTRL")) ||
         pressedModifiers.contains(QStringLiteral("KEY_RIGHTCTRL")) ||
         pressedModifiers.contains(QStringLiteral("KEY_LEFTALT")) ||
         pressedModifiers.contains(QStringLiteral("KEY_RIGHTALT")) ||
         pressedModifiers.contains(QStringLiteral("KEY_LEFTMETA")) ||
         pressedModifiers.contains(QStringLiteral("KEY_RIGHTMETA"));
}

} // namespace KDEKeyCast
