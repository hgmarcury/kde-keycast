/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "WaylandEventDispatcher.h"

#include "WaylandConnection.h"

#include <QSocketNotifier>

WaylandEventDispatcher::WaylandEventDispatcher(QObject *parent)
    : QObject(parent)
{
}

WaylandEventDispatcher::~WaylandEventDispatcher()
{
    stop();
}

bool WaylandEventDispatcher::start(WaylandConnection &connection)
{
    stop();

    const int fd = connection.socketFd();

    if (fd < 0)
        return false;

    connection_ = &connection;
    notifier_ = new QSocketNotifier(fd, QSocketNotifier::Read, this);

    connect(notifier_, &QSocketNotifier::activated, this,
            [this](qintptr) {
                if (!connection_ || !connection_->display())
                    return;

                if (!connection_->dispatchPending())
                    return;

                connection_->flush();
            });

    return true;
}

void WaylandEventDispatcher::stop()
{
    delete notifier_;
    notifier_ = nullptr;
    connection_ = nullptr;
}
