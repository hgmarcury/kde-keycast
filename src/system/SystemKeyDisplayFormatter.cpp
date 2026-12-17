/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "SystemKeyDisplayFormatter.h"

namespace KDEKeyCast {

QStringList SystemKeyDisplayFormatter::format(SystemKeyType type,
                                               const SystemState &state) {
    switch (type) {
    case SystemKeyType::Volume:
        return QStringList{
            state.realAudioMuted
                ? QStringLiteral("🔇 %1%").arg(state.realAudioVolumePercent)
                : QStringLiteral("🔊 %1%").arg(state.realAudioVolumePercent)};

    case SystemKeyType::Microphone:
        return QStringList{
            state.realMicMuted
                ? QStringLiteral("🔇 %1%").arg(state.realMicVolumePercent)
                : QStringLiteral("🎙 %1%").arg(state.realMicVolumePercent)};

    case SystemKeyType::Playback:
        return QStringList{
            state.mprisPlaybackStatus == QStringLiteral("Playing")
                ? QStringLiteral("Ⅱ")
                : QStringLiteral("▶")};

    case SystemKeyType::Repeat:
        return QStringList{
            state.mprisLoopStatus == QStringLiteral("Playlist")
                ? QStringLiteral("↻∞")
                : QStringLiteral("↻")};

    case SystemKeyType::Shuffle:
        return QStringList{
            state.mprisShuffle ? QStringLiteral("🔀")
                               : QStringLiteral("⇄")};

    case SystemKeyType::Brightness:
        return QStringList{
            QStringLiteral("☀ %1%").arg(state.brightnessPercent)};

    case SystemKeyType::Wifi:
        return QStringList{
            state.wifiEnabled && state.wifiHardwareEnabled
                ? QStringLiteral("📶")
                : QStringLiteral("⊘")};

    case SystemKeyType::Wwan:
        return QStringList{
            state.wwanEnabled && state.wwanHardwareEnabled
                ? QStringLiteral("📡")
                : QStringLiteral("⊘")};

    case SystemKeyType::Bluetooth:
        return QStringList{
            state.bluetoothPowered ? QStringLiteral("ᛒ")
                                   : QStringLiteral("⊘")};

    case SystemKeyType::Rfkill:
        return QStringList{
            state.allRadiosEnabled ? QStringLiteral("📡")
                                   : QStringLiteral("⊘")};

    case SystemKeyType::Touchpad:
        return QStringList{
            state.touchpadEnabled ? QStringLiteral("⌁")
                                  : QStringLiteral("⊘")};

    case SystemKeyType::Unknown:
        return {};
    }

    return {};
}

} // namespace KDEKeyCast
