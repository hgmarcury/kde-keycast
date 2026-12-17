/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QString>

namespace KDEKeyCast {

class DesktopFileManager
{
public:
    QString userDesktopFilePath() const;
    bool ensureUserDesktopFile() const;
    void updateDesktopFileIcon(const QString &iconName) const;
};

} // namespace KDEKeyCast
