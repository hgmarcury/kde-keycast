/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "VisibleEntryBuilder.h"

#include "../keyboard/KeyDisplayFormatter.h"

#include <QFontMetrics>
#include <QHash>

namespace KDEKeyCast {

VisibleEntryBuildResult VisibleEntryBuilder::build(
    const QVector<VisualEntry> &visualQueue,
    int availableWidth,
    bool compactMode,
    const QFont &mainFont,
    int minimumBoxWidth,
    int spacing,
    int sideMargin,
    const SecondaryLegendProvider &secondaryLegendProvider) {

    VisibleEntryBuildResult result;
    QFontMetrics fm(mainFont);

    for (int i = visualQueue.size() - 1; i >= 0; --i) {
        const VisualEntry &entry = visualQueue[i];

        QStringList visualKeys;

        const bool isShiftWheel =
            entry.combination && entry.keys.size() == 2 &&
            entry.keys.at(0) == QStringLiteral("Shift") &&
            (entry.keys.at(1).startsWith(QStringLiteral("Wheel ")) ||
             entry.keys.at(1).startsWith(QStringLiteral("◎")));

        bool hasWheelComponent = false;

        for (const QString &key : entry.keys) {
            if (key.startsWith(QStringLiteral("Wheel ")) ||
                key.startsWith(QStringLiteral("◎"))) {
                hasWheelComponent = true;
                break;
            }
        }

        const bool compactWheelCombination =
            !compactMode && entry.combination && entry.keys.size() >= 3 &&
            hasWheelComponent;

        if (entry.maskKeyboard &&
            (entry.keyboardEntry || (entry.combination && !isShiftWheel))) {
            for (const QString &key : entry.keys) {
                Q_UNUSED(key);
                visualKeys.append(QStringLiteral("•"));
            }
        } else {
            for (const QString &key : entry.keys) {
                QString visualKey = key;

                if (compactMode) {
                    visualKey =
                        KeyDisplayFormatter::compactDisplayName(key);
                } else {
                    visualKey =
                        KeyDisplayFormatter::translatedDisplayName(key);

                    if (compactWheelCombination) {
                        const QString compactKey =
                            KeyDisplayFormatter::compactDisplayName(key);

                        if (compactKey.size() < visualKey.size())
                            visualKey = compactKey;
                    }
                }

                visualKeys.append(visualKey);
            }
        }

        const QString primary = visualKeys.join(QStringLiteral(" + "));

        QStringList secondary;
        QStringList keySecondary;

        if (visualKeys.size() > 1) {
            for (const QString &key : visualKeys) {
                const QString symbol =
                    KeyDisplayFormatter::compactDisplayName(key);

                if (symbol != key && !symbol.isEmpty())
                    keySecondary.append(symbol);
                else
                    keySecondary.append(QString());
            }
        }

        if (!compactMode && visualKeys.size() == 1 &&
            entry.linuxKeyCode >= 0) {

            if (secondaryLegendProvider) {
                secondary =
                    secondaryLegendProvider(entry.linuxKeyCode, primary);
            }

            static const QHash<QString, QString> specialSymbols = {
                {"Space", "␣"},
                {"Home", "⇱"},
                {"End", "⇲"},
                {"Page Up", "⇞"},
                {"Page Down", "⇟"},
                {"PgUp", "⇞"},
                {"PgDn", "⇟"},
                {"Insert", "Ins"},
                {"Ins", "Ins"},
                {"Delete", "⌦"},
                {"Del", "⌦"},
                {"Print", "⎙"},
                {"PrtSc", "⎙"},
                {"SysRq", "SysRq"},
                {"Pause", "Ⅱ"},
                {"Pause Break", "Ⅱ"},
                {"Scroll Lock", "ScrLk"},
                {"ScrLk", "ScrLk"},
                {"Num Lock", "Num"},
                {"Num", "Num"},
                {"Caps Lock", "⇪"},
                {"Esc", "Esc"},
                {"Enter", "↵"},
                {"Backspace", "⌫"},
                {"Tab", "⇥"}};

            if (specialSymbols.contains(primary)) {
                const QString symbol = specialSymbols.value(primary);

                if (!secondary.contains(symbol))
                    secondary.prepend(symbol);
            }
        }

        if (entry.keyboardEntry && entry.maskKeyboard) {
            secondary.clear();
            keySecondary.clear();
        }

        int boxWidth = 0;

        if (entry.combination && entry.keys.size() > 1) {
            const int comboSeparatorGap = 8;
            const int comboSeparatorWidth =
                fm.horizontalAdvance(QStringLiteral("+"));

            for (int k = 0; k < visualKeys.size(); ++k) {
                const int componentWidth =
                    qMax(minimumBoxWidth,
                         fm.horizontalAdvance(visualKeys.at(k)) + 28);

                boxWidth += componentWidth;

                if (k + 1 < visualKeys.size())
                    boxWidth +=
                        comboSeparatorGap * 2 + comboSeparatorWidth;
            }
        } else {
            QString widthText = primary;

            if (!secondary.isEmpty())
                widthText += QStringLiteral("  ");

            const int textWidth = fm.horizontalAdvance(widthText);
            boxWidth = qMax(minimumBoxWidth, textWidth + 28);
        }

        qreal spotlightScale = 1.0;

        if (entry.spotlight && entry.combination) {
            const int originalWidth = boxWidth;
            const int desiredExtra = (originalWidth * 18 + 99) / 100;
            const int spacingRequired =
                result.entries.isEmpty() ? 0 : spacing;

            const int availableForEntry =
                availableWidth - sideMargin * 2 - result.usedWidth -
                spacingRequired;

            const int actualExtra =
                qBound(0, availableForEntry - originalWidth, desiredExtra);

            boxWidth += actualExtra;
            spotlightScale =
                1.0 + static_cast<qreal>(actualExtra) / originalWidth;
        }

        const int requiredWidth =
            result.entries.isEmpty() ? boxWidth : boxWidth + spacing;

        if (result.usedWidth + requiredWidth + sideMargin * 2 >
            availableWidth) {
            break;
        }

        result.entries.prepend(
            PreparedVisualEntry{i, boxWidth, primary, secondary,
                                keySecondary, visualKeys, spotlightScale});

        result.usedWidth += requiredWidth;
    }

    return result;
}

} // namespace KDEKeyCast
