/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QString>

class QWidget;

namespace KDEKeyCast {

class StatusToast
{
public:
    static void showInputError(
        QWidget *parent,
        const QString &error
    );
};

} // namespace KDEKeyCast
