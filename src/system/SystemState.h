/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QString>

namespace KDEKeyCast {

struct SystemState {
    QString mprisPlaybackStatus = QStringLiteral("Stopped");
    QString mprisLoopStatus = QStringLiteral("None");
    bool mprisShuffle = false;

    bool realAudioMuted = false;
    int realAudioVolumePercent = 0;

    bool realMicMuted = false;
    int realMicVolumePercent = 0;

    bool wifiEnabled = false;
    bool wifiHardwareEnabled = true;
    bool wifiStateKnown = false;

    bool wwanEnabled = false;
    bool wwanHardwareEnabled = true;
    bool wwanStateKnown = false;

    bool bluetoothPowered = false;
    bool bluetoothStateKnown = false;

    bool allRadiosEnabled = true;
    bool rfkillStateKnown = false;

    int brightnessPercent = 0;

    bool touchpadEnabled = true;
    bool touchpadStateKnown = false;
};

} // namespace KDEKeyCast
