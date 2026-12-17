/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "ComposeSequence.h"

namespace KDEKeyCast {

void ComposeSequence::append(const QString &key, const QStringList &legends) {
    m_keys.append(key);
    m_legends.append(legends);
}

int ComposeSequence::size() const {
    return m_keys.size();
}

bool ComposeSequence::isEmpty() const {
    return m_keys.isEmpty();
}

const QStringList &ComposeSequence::keys() const {
    return m_keys;
}

const QVector<QStringList> &ComposeSequence::legends() const {
    return m_legends;
}

void ComposeSequence::clear() {
    m_keys.clear();
    m_legends.clear();
}

} // namespace KDEKeyCast
