/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "SystemState.h"

namespace KDEKeyCast {

class SystemStateMonitor
{
public:
    void refresh(SystemState &state) const;
};

} // namespace KDEKeyCast
