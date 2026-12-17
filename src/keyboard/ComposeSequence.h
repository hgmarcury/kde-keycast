/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <QStringList>
#include <QVector>

namespace KDEKeyCast {

class ComposeSequence {
public:
    void append(const QString &key, const QStringList &legends);

    int size() const;
    bool isEmpty() const;

    const QStringList &keys() const;
    const QVector<QStringList> &legends() const;

    void clear();

private:
    QStringList m_keys;
    QVector<QStringList> m_legends;
};

} // namespace KDEKeyCast
