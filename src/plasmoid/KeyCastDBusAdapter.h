// SPDX-FileCopyrightText: 2026 Marc G.
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>
#include <QDBusConnection>
#include <QDBusServiceWatcher>
#include <QDBusPendingCallWatcher>
#include <QVariantMap>

class KeyCastDBusSignalReceiver : public QObject
{
    Q_OBJECT

public:
    explicit KeyCastDBusSignalReceiver(QObject *parent = nullptr)
        : QObject(parent)
    {
    }

Q_SIGNALS:
    void stateReceived(const QVariantMap &state);

public Q_SLOTS:
    void handleStateChanged(const QVariantMap &state)
    {
        Q_EMIT stateReceived(state);
    }
};

class KeyCastDBusAdapter : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QVariantMap state READ state NOTIFY stateChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit KeyCastDBusAdapter(QObject *parent = nullptr);

    QVariantMap state() const;
    bool connected() const;
    QString lastError() const;

    Q_INVOKABLE void refresh();
    Q_INVOKABLE bool setOption(const QString &name, const QVariant &value);
    Q_INVOKABLE void appletHeartbeat();
    Q_INVOKABLE void showMainWindow();
    Q_INVOKABLE void setMainWindowVisible(bool visible);
    Q_INVOKABLE void quitApplication();

Q_SIGNALS:
    void stateChanged();
    void connectedChanged();
    void lastErrorChanged();

private:
    void handleServiceOwnerChanged(const QString &service,
                                   const QString &oldOwner,
                                   const QString &newOwner);
    void handleStateChanged(const QVariantMap &state);
    void handleCallFinished(QDBusPendingCallWatcher *watcher);

private:
    void setConnected(bool connected);
    void setLastError(const QString &error);
    void sendCall(const QString &method,
                  const QVariant &value = QVariant(),
                  bool expectsBooleanResult = false);

    static constexpr auto Service = "org.kde.KDEKeyCast";
    static constexpr auto ObjectPath = "/KDEKeyCast";
    static constexpr auto Interface = "org.kde.KDEKeyCast";

    KeyCastDBusSignalReceiver m_signalReceiver;
    QDBusConnection m_bus;
    QDBusServiceWatcher m_serviceWatcher;
    QVariantMap m_state;
    QString m_lastError;
    bool m_connected = false;
};
