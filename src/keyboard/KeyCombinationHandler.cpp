/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "KeyCombinationHandler.h"

namespace KDEKeyCast {

void KeyCombinationHandler::startIfNeeded(
    bool &active,
    QStringList &combination,
    QString &currentKey,
    const QStringList &modifiers) {

    if (active)
        return;

    active = true;
    combination = modifiers;
    currentKey.clear();
}

void KeyCombinationHandler::setCurrentKey(
    QStringList &combination,
    QString &currentKey,
    const QString &key) {

    currentKey = key;

    if (!currentKey.isEmpty() && !combination.contains(currentKey))
        combination.append(currentKey);
}

QStringList KeyCombinationHandler::finish(
    bool &active,
    QStringList &combination,
    QString &currentKey) {

    if (!active)
        return {};

    if (!currentKey.isEmpty() && !combination.contains(currentKey))
        combination.append(currentKey);

    const QStringList result = combination;

    combination.clear();
    currentKey.clear();
    active = false;

    return result;
}

void KeyCombinationHandler::reset(
    bool &active,
    QStringList &combination,
    QString &currentKey) {

    active = false;
    combination.clear();
    currentKey.clear();
}

} // namespace KDEKeyCast
