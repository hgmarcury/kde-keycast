/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "KeyDisplayFormatter.h"

#include <QCoreApplication>
#include <QHash>

namespace KDEKeyCast {

bool KeyDisplayFormatter::isModifier(const QString &key) {
    return key == QStringLiteral("KEY_LEFTCTRL") ||
           key == QStringLiteral("KEY_RIGHTCTRL") ||
           key == QStringLiteral("KEY_LEFTALT") ||
           key == QStringLiteral("KEY_RIGHTALT") ||
           key == QStringLiteral("KEY_LEFTSHIFT") ||
           key == QStringLiteral("KEY_RIGHTSHIFT") ||
           key == QStringLiteral("KEY_LEFTMETA") ||
           key == QStringLiteral("KEY_RIGHTMETA");
  }

bool KeyDisplayFormatter::isShiftOnlyTextKey(const QString &visualName) {
    /*
     * Shift modifica directamente caracteres de texto:
     *
     *     a -> A
     *     1 -> !
     *     ñ -> Ñ
     *     , -> ;
     *
     * En estos casos no mostramos Shift.
     *
     * Las teclas especiales como:
     *
     *     ↑
     *     ↓
     *     F1
     *     Home
     *
     * sí deben mostrar la combinación con Shift.
     */

    if (visualName.isEmpty())
      return false;

    if (visualName.size() != 1)
      return false;

    const QChar ch = visualName.at(0);

    /*
     * Las flechas y otros símbolos que usamos como representación
     * visual de teclas especiales NO son caracteres de texto para
     * este propósito.
     */
    switch (ch.unicode()) {

    case 0x2190: // ←
    case 0x2191: // ↑
    case 0x2192: // →
    case 0x2193: // ↓
    case 0x21E7: // ⇧
    case 0x21E8: // ⇨
    case 0x21E9: // ⇩
    case 0x21EA: // ⇪
    case 0x2302: // ⌂
    case 0x232B: // ⌫
    case 0x2326: // ⌦
      return false;

    default:
      break;
    }

    return true;
  }

QString KeyDisplayFormatter::displayName(const QString &name) {
    static const QHash<QString, QString> map = {

        {"KEY_LEFTCTRL", "Ctrl"},
        {"KEY_RIGHTCTRL", "Ctrl"},

        {"KEY_LEFTALT", "Alt"},
        {"KEY_RIGHTALT", "AltGr"},

        {"KEY_LEFTSHIFT", "Shift"},
        {"KEY_RIGHTSHIFT", "Shift"},

        {"KEY_LEFTMETA", "⌘"},
        {"KEY_RIGHTMETA", "⌘"},

        /*
         * ---------------------------------------------------------------
         * Teclas especiales compactas
         * ---------------------------------------------------------------
         */

        {"KEY_ESC", "Esc"},
        {"KEY_ENTER", "↵"},
        {"KEY_BACKSPACE", "⌫"},
        {"KEY_TAB", "⇥"},
        {"KEY_SPACE", "␣"},
        {"KEY_CAPSLOCK", "⇪"},

        /*
         * Navegación.
         */

        {"KEY_UP", "↑"},
        {"KEY_DOWN", "↓"},
        {"KEY_LEFT", "←"},
        {"KEY_RIGHT", "→"},

        {"KEY_HOME", "Home"},
        {"KEY_END", "End"},
        {"KEY_PAGEUP", "PgUp"},
        {"KEY_PAGEDOWN", "PgDn"},

        {"KEY_INSERT", "Ins"},
        {"KEY_DELETE", "Del"},

        /*
         * Sistema.
         */

        {"KEY_PRINT", "PrtSc"},
        {"KEY_SYSRQ", "SysRq"},
        {"KEY_PAUSE", "Pause"},
        {"KEY_SCROLLLOCK", "ScrLk"},
        {"KEY_NUMLOCK", "Num"},

        /*
         * Función.
         */

        {"KEY_F1", "F1"},
        {"KEY_F2", "F2"},
        {"KEY_F3", "F3"},
        {"KEY_F4", "F4"},
        {"KEY_F5", "F5"},
        {"KEY_F6", "F6"},
        {"KEY_F7", "F7"},
        {"KEY_F8", "F8"},
        {"KEY_F9", "F9"},
        {"KEY_F10", "F10"},
        {"KEY_F11", "F11"},
        {"KEY_F12", "F12"},

        /*
         * Ratón.
         */

        {"BTN_LEFT", "◀"},
        {"BTN_RIGHT", "▶"},
        {"BTN_MIDDLE", "●"},
        {"BTN_WHEEL_UP", "Mouse Wheel Up"},
        {"BTN_WHEEL_DOWN", "Mouse Wheel Down"},
        {"BTN_WHEEL_LEFT", "Mouse Wheel Left"},
        {"BTN_WHEEL_RIGHT", "Mouse Wheel Right"},
        {"BTN_SIDE", "🖱4"},
        {"BTN_EXTRA", "🖱5"}};

    if (map.contains(name))
      return map.value(name);

    if (name.startsWith(QStringLiteral("KEY_"))) {

      const QString key = name.mid(4);

      if (key.size() == 1)
        return key.toLower();

      return key;
    }

    return name;
  }

QString KeyDisplayFormatter::compactDisplayName(const QString &name) {
    static const QHash<QString, QString> map = {

        {"Ctrl", "⌃"},
        {"Alt", "⌥"},
        {"AltGr", "⎇"},
        {"Shift", "⇧"},
        {"Meta", "⌘"},

        {"Esc", "Esc"},
        {"Enter", "↵"},
        {"Backspace", "⌫"},
        {"Tab", "⇥"},
        {"Space", "␣"},
        {"Caps Lock", "⇪"},

        {"Home", "⇱"},
        {"End", "⇲"},
        {"Page Up", "⇞"},
        {"Page Down", "⇟"},

        {"Insert", "Ins"},
        {"Delete", "⌦"},

        {"Print", "⎙"},
        {"SysRq", "SysRq"},
        {"Pause", "Ⅱ"},
        {"Scroll Lock", "ScrLk"},
        {"Num Lock", "Num"},

        {"Mouse Left", "◀"},
        {"Mouse Right", "▶"},
        {"Mouse Middle", "●"},
        {"Mouse Wheel Up", "◎↑"},
        {"Mouse Wheel Down", "◎↓"},
        {"Mouse Wheel Left", "◎←"},
        {"Mouse Wheel Right", "◎→"},
        {"Mouse 4", "◀4"},
        {"Mouse 5", "▶5"}};

    if (map.contains(name))
      return map.value(name);

    return name;
  }

QString KeyDisplayFormatter::translatedDisplayName(const QString &name) {
    static const QHash<QString, QString> map = {
        {"Mouse Wheel Up", QCoreApplication::translate("KeyCast", "Mouse wheel ↑")},
        {"Mouse Wheel Down", QCoreApplication::translate("KeyCast", "Mouse wheel ↓")},
        {"Mouse Wheel Left", QCoreApplication::translate("KeyCast", "Mouse wheel ←")},
        {"Mouse Wheel Right", QCoreApplication::translate("KeyCast", "Mouse wheel →")},
        {"Wheel ↑", QCoreApplication::translate("KeyCast", "Wheel ↑")},
        {"Wheel ↓", QCoreApplication::translate("KeyCast", "Wheel ↓")},
        {"Wheel ←", QCoreApplication::translate("KeyCast", "Wheel ←")},
        {"Wheel →", QCoreApplication::translate("KeyCast", "Wheel →")}};

    return map.value(name, name);
  }

} // namespace KDEKeyCast
