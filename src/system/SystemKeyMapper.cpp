/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "SystemKeyMapper.h"

namespace KDEKeyCast {

SystemKeyType SystemKeyMapper::typeForLinuxCode(int linuxCode) {
    switch (linuxCode) {
    case 113:
    case 114:
    case 115:
        return SystemKeyType::Volume;

    case 248:
        return SystemKeyType::Microphone;

    case 164:
    case 207:
        return SystemKeyType::Playback;

    case 439:
        return SystemKeyType::Repeat;

    case 410:
        return SystemKeyType::Shuffle;

    case 224:
    case 225:
    case 243:
    case 592:
    case 593:
        return SystemKeyType::Brightness;

    case 238:
        return SystemKeyType::Wifi;

    case 246:
        return SystemKeyType::Wwan;

    case 237:
        return SystemKeyType::Bluetooth;

    case 247:
        return SystemKeyType::Rfkill;

    case 530:
    case 531:
    case 532:
        return SystemKeyType::Touchpad;

    default:
        return SystemKeyType::Unknown;
    }
}

} // namespace KDEKeyCast
