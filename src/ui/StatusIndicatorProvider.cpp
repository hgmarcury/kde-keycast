/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "StatusIndicatorProvider.h"

namespace KDEKeyCast {

QVector<StatusIndicator> StatusIndicatorProvider::collect(
    bool hideKeys,
    bool pauseInput,
    bool clickThrough,
    bool alwaysOnTop,
    bool onlyShortcuts,
    bool xkbReady,
    bool capsLock,
    bool numLock,
    bool scrollLock) {

    QVector<StatusIndicator> items;

    if (hideKeys)
        items.append(StatusIndicator::HideKeys);

    if (pauseInput)
        items.append(StatusIndicator::Pause);

    if (clickThrough)
        items.append(StatusIndicator::ClickThrough);

    if (alwaysOnTop)
        items.append(StatusIndicator::AlwaysOnTop);

    if (onlyShortcuts)
        items.append(StatusIndicator::OnlyShortcuts);

    if (xkbReady && capsLock)
        items.append(StatusIndicator::CapsLock);

    if (xkbReady && numLock)
        items.append(StatusIndicator::NumLock);

    if (xkbReady && scrollLock)
        items.append(StatusIndicator::ScrollLock);

    return items;
}

} // namespace KDEKeyCast
