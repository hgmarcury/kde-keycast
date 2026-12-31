// SPDX-FileCopyrightText: 2026 Marc G.
// SPDX-License-Identifier: GPL-3.0-or-later

#include "KeyCastDBusAdapter.h"

#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

KeyCastDBusAdapter::KeyCastDBusAdapter(QObject *parent)
    : QObject(parent)
    , m_signalReceiver()
    , m_bus(QDBusConnection::sessionBus())
    , m_serviceWatcher(QString::fromLatin1(Service),
                       m_bus,
                       QDBusServiceWatcher::WatchForOwnerChange,
                       this)
{
    connect(&m_serviceWatcher,
            &QDBusServiceWatcher::serviceOwnerChanged,
            this,
            &KeyCastDBusAdapter::handleServiceOwnerChanged);

    connect(&m_signalReceiver,
            &KeyCastDBusSignalReceiver::stateReceived,
            this,
            &KeyCastDBusAdapter::handleStateChanged);

    m_bus.connect(QString::fromLatin1(Service),
                  QString::fromLatin1(ObjectPath),
                  QString::fromLatin1(Interface),
                  QStringLiteral("stateChanged"),
                  QStringLiteral("a{sv}"),
                  &m_signalReceiver,
                  SLOT(handleStateChanged(QVariantMap)));

    if (m_bus.interface()) {
        const auto owner = m_bus.interface()->serviceOwner(QString::fromLatin1(Service));
        setConnected(owner.isValid() && !owner.value().isEmpty());
    }

    if (m_connected) {
        refresh();
    }
}

QVariantMap KeyCastDBusAdapter::state() const
{
    return m_state;
}

bool KeyCastDBusAdapter::connected() const
{
    return m_connected;
}

QString KeyCastDBusAdapter::lastError() const
{
    return m_lastError;
}

void KeyCastDBusAdapter::appletHeartbeat()
{
    if (m_connected) {
        sendCall(QStringLiteral("appletHeartbeat"));
    }
}

void KeyCastDBusAdapter::showMainWindow()
{
    if (!m_connected) {
        setLastError(tr("KDE KeyCast is not running."));
        return;
    }

    sendCall(QStringLiteral("showMainWindow"));
}

void KeyCastDBusAdapter::setMainWindowVisible(bool visible)
{
    if (!m_connected) {
        setLastError(tr("KDE KeyCast is not running."));
        return;
    }

    sendCall(QStringLiteral("setMainWindowVisible"), visible);
}

void KeyCastDBusAdapter::quitApplication()
{
    if (!m_connected) {
        setLastError(tr("KDE KeyCast is not running."));
        return;
    }

    sendCall(QStringLiteral("quitApplication"));
}

void KeyCastDBusAdapter::refresh()
{
    if (!m_connected) {
        return;
    }

    sendCall(QStringLiteral("getState"));
}

bool KeyCastDBusAdapter::setOption(const QString &name, const QVariant &value)
{
    if (!m_connected) {
        setLastError(tr("KDE KeyCast is not running."));
        return false;
    }

    static const QHash<QString, QString> booleanOptions = {
        {QStringLiteral("alwaysOnTop"), QStringLiteral("setAlwaysOnTop")},
        {QStringLiteral("pauseInput"), QStringLiteral("setPauseInput")},
        {QStringLiteral("onlyShortcuts"), QStringLiteral("setOnlyShortcuts")},
        {QStringLiteral("clickThrough"), QStringLiteral("setClickThrough")},
        {QStringLiteral("mouseEffectEnabled"), QStringLiteral("setMouseEffectEnabled")},
        {QStringLiteral("hideKeys"), QStringLiteral("setHideKeys")},
        {QStringLiteral("spotlightEffectEnabled"), QStringLiteral("setSpotlightEffectEnabled")},
        {QStringLiteral("lightMode"), QStringLiteral("setLightMode")},
        {QStringLiteral("compactMode"), QStringLiteral("setCompactMode")},
    };

    const auto it = booleanOptions.constFind(name);
    if (it != booleanOptions.cend()) {
        if (!value.canConvert<bool>()) {
            setLastError(tr("Invalid value for option '%1'.").arg(name));
            return false;
        }

        sendCall(it.value(), value.toBool(), name == QLatin1String("mouseEffectEnabled"));
        return true;
    }

    if (name == QLatin1String("displayDurationMs")) {
        bool ok = false;
        const qlonglong duration = value.toLongLong(&ok);
        if (!ok) {
            setLastError(tr("Invalid display duration."));
            return false;
        }

        const qlonglong boundedDuration = qBound(500LL, duration, 5000LL);
        sendCall(QStringLiteral("setDisplayDurationMs"),
                 QVariant::fromValue(boundedDuration));
        return true;
    }

    setLastError(tr("Unknown option '%1'.").arg(name));
    return false;
}

void KeyCastDBusAdapter::handleServiceOwnerChanged(const QString &service,
                                                   const QString &oldOwner,
                                                   const QString &newOwner)
{
    Q_UNUSED(service)
    Q_UNUSED(oldOwner)

    const bool available = !newOwner.isEmpty();
    setConnected(available);

    if (available) {
        refresh();
    } else {
        m_state.clear();
        Q_EMIT stateChanged();
        setLastError({});
    }
}

void KeyCastDBusAdapter::handleStateChanged(const QVariantMap &state)
{
    if (m_state == state) {
        return;
    }

    m_state = state;
    Q_EMIT stateChanged();
}

void KeyCastDBusAdapter::handleCallFinished(QDBusPendingCallWatcher *watcher)
{
    const bool isStateRequest = watcher->property("keyCastStateRequest").toBool();
    const bool expectsBooleanResult = watcher->property("keyCastBooleanResult").toBool();

    if (watcher->isError()) {
        setLastError(watcher->error().message());
        watcher->deleteLater();
        return;
    }

    if (isStateRequest) {
        const QDBusPendingReply<QVariantMap> reply = *watcher;
        if (reply.isError()) {
            setLastError(reply.error().message());
        } else {
            handleStateChanged(reply.value());
            setLastError({});
        }
    } else if (expectsBooleanResult) {
        const QDBusPendingReply<bool> reply = *watcher;
        if (reply.isError()) {
            setLastError(reply.error().message());
        } else if (!reply.value()) {
            setLastError(tr("KDE KeyCast could not apply that option."));
        } else {
            setLastError({});
        }
    } else {
        setLastError({});
    }

    watcher->deleteLater();
}

void KeyCastDBusAdapter::setConnected(bool connected)
{
    if (m_connected == connected) {
        return;
    }

    m_connected = connected;
    Q_EMIT connectedChanged();
}

void KeyCastDBusAdapter::setLastError(const QString &error)
{
    if (m_lastError == error) {
        return;
    }

    m_lastError = error;
    Q_EMIT lastErrorChanged();
}

void KeyCastDBusAdapter::sendCall(const QString &method,
                                  const QVariant &value,
                                  bool expectsBooleanResult)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(Service),
        QString::fromLatin1(ObjectPath),
        QString::fromLatin1(Interface),
        method);

    if (value.isValid()) {
        message << value;
    }

    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(message), this);
    watcher->setProperty("keyCastStateRequest", method == QLatin1String("getState"));
    watcher->setProperty("keyCastBooleanResult", expectsBooleanResult);

    connect(watcher,
            &QDBusPendingCallWatcher::finished,
            this,
            &KeyCastDBusAdapter::handleCallFinished);
}
