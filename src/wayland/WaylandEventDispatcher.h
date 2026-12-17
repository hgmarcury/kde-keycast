/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QObject>

class QSocketNotifier;
class WaylandConnection;

class WaylandEventDispatcher : public QObject
{
public:
    explicit WaylandEventDispatcher(QObject *parent = nullptr);
    ~WaylandEventDispatcher() override;

    WaylandEventDispatcher(const WaylandEventDispatcher &) = delete;
    WaylandEventDispatcher &operator=(const WaylandEventDispatcher &) = delete;

    bool start(WaylandConnection &connection);
    void stop();

private:
    WaylandConnection *connection_ = nullptr;
    QSocketNotifier *notifier_ = nullptr;
};
