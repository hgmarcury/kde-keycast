/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "SystemStateDisplayUpdater.h"

#include "SystemKeyMapper.h"

#include <QString>
#include <QStringList>

namespace KDEKeyCast {

void SystemStateDisplayUpdater::update(
    const SystemState &systemState,
    QVector<VisualEntry> &visualQueue) {

    const QString volumeText =
        QStringLiteral("%1 %2%")
            .arg(systemState.realAudioMuted ? QStringLiteral("🔇")
                                            : QStringLiteral("🔊"))
            .arg(systemState.realAudioVolumePercent);

    const QString micText =
        QStringLiteral("%1 %2%")
            .arg(systemState.realMicMuted ? QStringLiteral("🔇")
                                          : QStringLiteral("🎙"))
            .arg(systemState.realMicVolumePercent);

    const QString playbackText =
        systemState.mprisPlaybackStatus == QStringLiteral("Playing")
            ? QStringLiteral("Ⅱ")
            : QStringLiteral("▶");

    QString repeatText = QStringLiteral("↻");

    if (systemState.mprisLoopStatus == QStringLiteral("Playlist")) {
        repeatText = QStringLiteral("↻∞");
    } else if (systemState.mprisLoopStatus == QStringLiteral("None")) {
        repeatText = QStringLiteral("↻");
    }

    const QString shuffleText =
        systemState.mprisShuffle ? QStringLiteral("🔀")
                                 : QStringLiteral("⇄");

    const QString brightnessText =
        QStringLiteral("☀ %1%").arg(systemState.brightnessPercent);

    const QString wifiText =
        systemState.wifiEnabled && systemState.wifiHardwareEnabled
            ? QStringLiteral("📶")
            : QStringLiteral("⊘");

    const QString wwanText =
        systemState.wwanEnabled && systemState.wwanHardwareEnabled
            ? QStringLiteral("📡")
            : QStringLiteral("⊘");

    const QString bluetoothText =
        systemState.bluetoothPowered ? QStringLiteral("ᛒ")
                                     : QStringLiteral("⊘");

    const QString rfkillText =
        systemState.allRadiosEnabled ? QStringLiteral("📡")
                                     : QStringLiteral("⊘");

    const QString touchpadText =
        systemState.touchpadEnabled ? QStringLiteral("⌁")
                                    : QStringLiteral("⊘");

    for (auto &entry : visualQueue) {
        const auto type =
            SystemKeyMapper::typeForLinuxCode(entry.linuxKeyCode);

        switch (type) {
        case SystemKeyType::Volume:
            entry.keys = QStringList{volumeText};
            break;

        case SystemKeyType::Microphone:
            entry.keys = QStringList{micText};
            break;

        case SystemKeyType::Playback:
            entry.keys = QStringList{playbackText};
            break;

        case SystemKeyType::Repeat:
            entry.keys = QStringList{repeatText};
            break;

        case SystemKeyType::Shuffle:
            entry.keys = QStringList{shuffleText};
            break;

        case SystemKeyType::Brightness:
            entry.keys = QStringList{brightnessText};
            break;

        case SystemKeyType::Wifi:
            if (systemState.wifiStateKnown)
                entry.keys = QStringList{wifiText};
            break;

        case SystemKeyType::Wwan:
            if (systemState.wwanStateKnown)
                entry.keys = QStringList{wwanText};
            break;

        case SystemKeyType::Bluetooth:
            if (systemState.bluetoothStateKnown)
                entry.keys = QStringList{bluetoothText};
            break;

        case SystemKeyType::Rfkill:
            if (systemState.rfkillStateKnown)
                entry.keys = QStringList{rfkillText};
            break;

        case SystemKeyType::Touchpad:
            if (systemState.touchpadStateKnown)
                entry.keys = QStringList{touchpadText};
            break;

        case SystemKeyType::Unknown:
            break;
        }
    }
}

} // namespace KDEKeyCast
