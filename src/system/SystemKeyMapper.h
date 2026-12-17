/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

namespace KDEKeyCast {

enum class SystemKeyType {
    Unknown,
    Volume,
    Microphone,
    Playback,
    Repeat,
    Shuffle,
    Brightness,
    Wifi,
    Wwan,
    Bluetooth,
    Rfkill,
    Touchpad
};

class SystemKeyMapper {
public:
    static SystemKeyType typeForLinuxCode(int linuxCode);
};

} // namespace KDEKeyCast
