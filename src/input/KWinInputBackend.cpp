/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "KWinInputBackend.h"

#include <utility>

namespace KDEKeyCast {

namespace {
constexpr auto kObjectPath = "/KDEKeyCast";
constexpr auto kInterface = "org.kde.KDEKeyCast";
constexpr auto kSignal = "inputEvent";
constexpr auto kSlotSignature =
    SLOT(handleInputEvent(QString,QString,int,QString,QString,int,double,uint));
}

KWinInputBackend::KWinInputBackend(QObject *parent)
    : QObject(parent)
    , m_bus(QDBusConnection::sessionBus())
{
}

KWinInputBackend::~KWinInputBackend()
{
    stop();
}

bool KWinInputBackend::start(EventHandler handler)
{
    if (m_connected) {
        return true;
    }

    if (!handler) {
        return false;
    }

    m_handler = std::move(handler);

    m_connected = m_bus.connect(QString(),
                                QString::fromLatin1(kObjectPath),
                                QString::fromLatin1(kInterface),
                                QString::fromLatin1(kSignal),
                                this,
                                kSlotSignature);

    if (!m_connected) {
        m_handler = {};
    }

    return m_connected;
}

void KWinInputBackend::stop()
{
    if (m_connected) {
        m_bus.disconnect(QString(),
                         QString::fromLatin1(kObjectPath),
                         QString::fromLatin1(kInterface),
                         QString::fromLatin1(kSignal),
                         this,
                         kSlotSignature);
        m_connected = false;
    }

    m_handler = {};
}

void KWinInputBackend::handleInputEvent(const QString &device,
                                        const QString &action,
                                        int linuxCode,
                                        const QString &keyName,
                                        const QString &text,
                                        int mouseAxis,
                                        double wheelDelta,
                                        uint timestamp)
{
    if (!m_handler) {
        return;
    }

    InputEvent event;

    if (device == QLatin1String("keyboard")) {
        event.device = InputDevice::Keyboard;
    } else if (device == QLatin1String("mouse")) {
        event.device = InputDevice::Mouse;
    } else {
        return;
    }

    if (action == QLatin1String("pressed")) {
        event.action = InputAction::Pressed;
    } else if (action == QLatin1String("released")) {
        event.action = InputAction::Released;
    } else if (action == QLatin1String("wheel")) {
        event.action = InputAction::Wheel;
    } else {
        return;
    }

    event.linuxCode = linuxCode;
    event.keyName = keyName;
    event.text = text;
    event.wheelDelta = wheelDelta;
    event.timestamp = timestamp;

    switch (mouseAxis) {
    case 1:
        event.mouseAxis = MouseAxis::Vertical;
        break;
    case 2:
        event.mouseAxis = MouseAxis::Horizontal;
        break;
    default:
        event.mouseAxis = MouseAxis::None;
        break;
    }

    m_handler(event);
}

} // namespace KDEKeyCast
