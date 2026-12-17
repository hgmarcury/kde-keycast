/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include "SystemKeyMapper.h"
#include "SystemState.h"

#include <QStringList>

namespace KDEKeyCast {

class SystemKeyDisplayFormatter {
public:
    static QStringList format(SystemKeyType type,
                              const SystemState &state);
};

} // namespace KDEKeyCast
