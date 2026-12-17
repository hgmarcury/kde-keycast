/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "SystemStateMonitor.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDir>
#include <QFile>
#include <QIODevice>
#include <QProcess>
#include <QRegularExpression>
#include <QStringList>
#include <QVariant>
#include <QtMath>

namespace KDEKeyCast {

void SystemStateMonitor::refresh(SystemState &state) const
{
    auto readDBusProperty = [](const QDBusConnection &bus,
                               const QString &service,
                               const QString &path,
                               const QString &interface,
                               const QString &property) -> QVariant {
        QDBusInterface props(service, path,
                             QStringLiteral("org.freedesktop.DBus.Properties"),
                             bus);

        if (!props.isValid())
            return QVariant();

        const QDBusMessage reply =
            props.call(QStringLiteral("Get"), interface, property);

        if (reply.type() != QDBusMessage::ReplyMessage)
            return QVariant();

        const QList<QVariant> args = reply.arguments();

        if (args.isEmpty())
            return QVariant();

        const QVariant outer = args.first();

        if (!outer.canConvert<QDBusVariant>())
            return QVariant();

        return qvariant_cast<QDBusVariant>(outer).variant();
    };

    // MPRIS

    QString playbackStatus = QStringLiteral("Stopped");
    QString loopStatus = QStringLiteral("None");
    bool shuffle = false;
    QString activePlayer;

    const QDBusConnection sessionBus = QDBusConnection::sessionBus();
    QDBusConnectionInterface *busInterface = sessionBus.interface();

    auto playerProperty = [&](const QString &service,
                              const QString &property) -> QVariant {
        return readDBusProperty(
            sessionBus, service, QStringLiteral("/org/mpris/MediaPlayer2"),
            QStringLiteral("org.mpris.MediaPlayer2.Player"), property);
    };

    auto readPlayerStatus = [&](const QString &service) -> QString {
        return playerProperty(service, QStringLiteral("PlaybackStatus"))
            .toString();
    };

    if (busInterface &&
        busInterface->isServiceRegistered(
            QStringLiteral("org.mpris.MediaPlayer2.playerctld"))) {

        const QString status =
            readPlayerStatus(QStringLiteral("org.mpris.MediaPlayer2.playerctld"));

        if (status == QStringLiteral("Playing") ||
            status == QStringLiteral("Paused") ||
            status == QStringLiteral("Stopped")) {
            activePlayer = QStringLiteral("org.mpris.MediaPlayer2.playerctld");
            playbackStatus = status;
        }
    }

    if (activePlayer.isEmpty() && busInterface) {
        const QStringList services = busInterface->registeredServiceNames();
        QString pausedPlayer;

        for (const QString &service : services) {
            if (!service.startsWith(
                    QStringLiteral("org.mpris.MediaPlayer2."))) {
                continue;
            }

            if (service ==
                QStringLiteral("org.mpris.MediaPlayer2.playerctld")) {
                continue;
            }

            const QString status = readPlayerStatus(service);

            if (status == QStringLiteral("Playing")) {
                activePlayer = service;
                playbackStatus = status;
                break;
            }

            if (status == QStringLiteral("Paused") && pausedPlayer.isEmpty())
                pausedPlayer = service;
        }

        if (activePlayer.isEmpty() && !pausedPlayer.isEmpty()) {
            activePlayer = pausedPlayer;
            playbackStatus = QStringLiteral("Paused");
        }
    }

    if (!activePlayer.isEmpty()) {
        const QString detectedLoop =
            playerProperty(activePlayer, QStringLiteral("LoopStatus")).toString();

        if (detectedLoop == QStringLiteral("None") ||
            detectedLoop == QStringLiteral("Track") ||
            detectedLoop == QStringLiteral("Playlist")) {
            loopStatus = detectedLoop;
        }

        const QVariant shuffleValue =
            playerProperty(activePlayer, QStringLiteral("Shuffle"));

        if (shuffleValue.isValid())
            shuffle = shuffleValue.toBool();
    }

    state.mprisPlaybackStatus = playbackStatus;
    state.mprisLoopStatus = loopStatus;
    state.mprisShuffle = shuffle;

    // PIPEWIRE / VOLUMEN Y MICRÓFONO

    auto readWpctlVolume = [](const QString &node, int &percent,
                              bool &muted) -> bool {
        QProcess process;
        process.start(QStringLiteral("wpctl"),
                      QStringList{QStringLiteral("get-volume"), node});

        if (!process.waitForFinished(120))
            return false;

        if (process.exitStatus() != QProcess::NormalExit ||
            process.exitCode() != 0) {
            return false;
        }

        const QString output =
            QString::fromLocal8Bit(process.readAllStandardOutput()).trimmed();

        if (output.isEmpty())
            return false;

        static const QRegularExpression re(
            QStringLiteral(R"(Volume:\s*([0-9]+(?:\.[0-9]+)?))"));

        const QRegularExpressionMatch match = re.match(output);

        if (!match.hasMatch())
            return false;

        bool ok = false;
        const double volume = match.captured(1).toDouble(&ok);

        if (!ok)
            return false;

        percent = qRound(volume * 100.0);
        muted = output.contains(QStringLiteral("[MUTED]"));

        return true;
    };

    int sinkVolume = state.realAudioVolumePercent;
    bool sinkMuted = state.realAudioMuted;

    if (readWpctlVolume(QStringLiteral("@DEFAULT_AUDIO_SINK@"),
                        sinkVolume, sinkMuted)) {
        state.realAudioVolumePercent = sinkVolume;
        state.realAudioMuted = sinkMuted;
    }

    int sourceVolume = state.realMicVolumePercent;
    bool sourceMuted = state.realMicMuted;

    if (readWpctlVolume(QStringLiteral("@DEFAULT_AUDIO_SOURCE@"),
                        sourceVolume, sourceMuted)) {
        state.realMicVolumePercent = sourceVolume;
        state.realMicMuted = sourceMuted;
    }

    // NETWORKMANAGER / WIFI Y WWAN

    const QDBusConnection systemBus = QDBusConnection::systemBus();
    const QString nmService =
        QStringLiteral("org.freedesktop.NetworkManager");
    const QString nmPath =
        QStringLiteral("/org/freedesktop/NetworkManager");
    const QString nmInterface =
        QStringLiteral("org.freedesktop.NetworkManager");

    const QVariant networking =
        readDBusProperty(systemBus, nmService, nmPath, nmInterface,
                         QStringLiteral("NetworkingEnabled"));

    const QVariant nmWifi =
        readDBusProperty(systemBus, nmService, nmPath, nmInterface,
                         QStringLiteral("WirelessEnabled"));

    const QVariant nmWifiHw =
        readDBusProperty(systemBus, nmService, nmPath, nmInterface,
                         QStringLiteral("WirelessHardwareEnabled"));

    if (networking.isValid() && nmWifi.isValid() && nmWifiHw.isValid()) {
        state.wifiEnabled = networking.toBool() && nmWifi.toBool();
        state.wifiHardwareEnabled = nmWifiHw.toBool();
        state.wifiStateKnown = true;
    }

    const QVariant nmWwan =
        readDBusProperty(systemBus, nmService, nmPath, nmInterface,
                         QStringLiteral("WwanEnabled"));

    const QVariant nmWwanHw =
        readDBusProperty(systemBus, nmService, nmPath, nmInterface,
                         QStringLiteral("WwanHardwareEnabled"));

    if (networking.isValid() && nmWwan.isValid() && nmWwanHw.isValid()) {
        state.wwanEnabled = networking.toBool() && nmWwan.toBool();
        state.wwanHardwareEnabled = nmWwanHw.toBool();
        state.wwanStateKnown = true;
    }

    // BLUETOOTH / BLUEZ

    bool foundBluetooth = false;
    bool anyBluetoothPowered = false;

    const QStringList bluetoothAdapters =
        QDir(QStringLiteral("/sys/class/bluetooth"))
            .entryList(QStringList{QStringLiteral("hci*")},
                       QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QString &adapter : bluetoothAdapters) {
        const QVariant powered = readDBusProperty(
            systemBus, QStringLiteral("org.bluez"),
            QStringLiteral("/org/bluez/") + adapter,
            QStringLiteral("org.bluez.Adapter1"), QStringLiteral("Powered"));

        if (!powered.isValid())
            continue;

        foundBluetooth = true;

        if (powered.toBool())
            anyBluetoothPowered = true;
    }

    if (foundBluetooth) {
        state.bluetoothPowered = anyBluetoothPowered;
        state.bluetoothStateKnown = true;
    }

    // RFKILL

    bool foundRfkill = false;
    bool blockedRadio = false;

    const QDir rfkillDir(QStringLiteral("/sys/class/rfkill"));

    const QStringList rfkillEntries =
        rfkillDir.entryList(QStringList{QStringLiteral("rfkill*")},
                            QDir::Dirs | QDir::NoDotAndDotDot);

    for (const QString &entry : rfkillEntries) {
        const QString base = rfkillDir.filePath(entry);

        QFile hardFile(base + QStringLiteral("/hard"));
        QFile softFile(base + QStringLiteral("/soft"));

        if (!hardFile.open(QIODevice::ReadOnly))
            continue;

        if (!softFile.open(QIODevice::ReadOnly))
            continue;

        const int hard = hardFile.readAll().trimmed().toInt();
        const int soft = softFile.readAll().trimmed().toInt();

        foundRfkill = true;

        if (hard != 0 || soft != 0)
            blockedRadio = true;
    }

    if (foundRfkill) {
        state.allRadiosEnabled = !blockedRadio;
        state.rfkillStateKnown = true;
    }

    // BRILLO

    const QDir backlightDir(QStringLiteral("/sys/class/backlight"));

    const QStringList backlights =
        backlightDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);

    int selectedBrightness = -1;
    int selectedMaximum = -1;

    for (const QString &device : backlights) {
        const QString base = backlightDir.filePath(device);

        QFile brightnessFile(base + QStringLiteral("/brightness"));
        QFile maximumFile(base + QStringLiteral("/max_brightness"));

        if (!brightnessFile.open(QIODevice::ReadOnly))
            continue;

        if (!maximumFile.open(QIODevice::ReadOnly))
            continue;

        bool okBrightness = false;
        bool okMaximum = false;

        const int current = QString::fromLatin1(brightnessFile.readAll())
                                .trimmed()
                                .toInt(&okBrightness);

        const int maximum = QString::fromLatin1(maximumFile.readAll())
                                .trimmed()
                                .toInt(&okMaximum);

        if (!okBrightness || !okMaximum || maximum <= 0)
            continue;

        selectedBrightness = current;
        selectedMaximum = maximum;
        break;
    }

    if (selectedMaximum > 0) {
        state.brightnessPercent =
            qRound(100.0 * static_cast<double>(selectedBrightness) /
                   static_cast<double>(selectedMaximum));

        state.brightnessPercent = qBound(0, state.brightnessPercent, 100);
    }

    // TOUCHPAD / KWIN

    QDBusInterface kwinManager(
        QStringLiteral("org.kde.KWin"),
        QStringLiteral("/org/kde/KWin/InputDevice"),
        QStringLiteral("org.freedesktop.DBus.Properties"), sessionBus);

    if (kwinManager.isValid()) {
        const QDBusMessage reply =
            kwinManager.call(QStringLiteral("Get"),
                             QStringLiteral("org.kde.KWin.InputDeviceManager"),
                             QStringLiteral("devicesSysNames"));

        if (reply.type() == QDBusMessage::ReplyMessage &&
            !reply.arguments().isEmpty()) {
            const QVariant outer = reply.arguments().first();

            if (outer.canConvert<QDBusVariant>()) {
                const QVariant devicesVariant =
                    qvariant_cast<QDBusVariant>(outer).variant();

                const QStringList devices = devicesVariant.toStringList();

                bool foundTouchpad = false;
                bool enabled = true;

                for (const QString &device : devices) {
                    const QString path =
                        QStringLiteral("/org/kde/KWin/InputDevice/") + device;

                    const QVariant isTouchpad = readDBusProperty(
                        sessionBus, QStringLiteral("org.kde.KWin"), path,
                        QStringLiteral("org.kde.KWin.InputDevice"),
                        QStringLiteral("touchpad"));

                    if (!isTouchpad.isValid() || !isTouchpad.toBool())
                        continue;

                    const QVariant deviceEnabled = readDBusProperty(
                        sessionBus, QStringLiteral("org.kde.KWin"), path,
                        QStringLiteral("org.kde.KWin.InputDevice"),
                        QStringLiteral("enabled"));

                    if (!deviceEnabled.isValid())
                        continue;

                    foundTouchpad = true;

                    if (!deviceEnabled.toBool()) {
                        enabled = false;
                        break;
                    }
                }

                if (foundTouchpad) {
                    state.touchpadEnabled = enabled;
                    state.touchpadStateKnown = true;
                }
            }
        }
    }
}

} // namespace KDEKeyCast
