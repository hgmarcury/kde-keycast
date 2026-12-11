/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "InputBackend.h"

#include <QDBusConnection>
#include <QObject>
#include <QString>

namespace KDEKeyCast {

class KWinInputBackend final : public QObject, public InputBackend
{
    Q_OBJECT

public:
    explicit KWinInputBackend(QObject *parent = nullptr);
    ~KWinInputBackend() override;

    bool start(EventHandler handler) override;
    void stop() override;

private slots:
    void handleInputEvent(const QString &device,
                          const QString &action,
                          int linuxCode,
                          const QString &keyName,
                          const QString &text,
                          int mouseAxis,
                          double wheelDelta,
                          uint timestamp);

private:
    QDBusConnection m_bus;
    EventHandler m_handler;
    bool m_connected = false;
};

} // namespace KDEKeyCast
