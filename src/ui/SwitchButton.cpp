/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "SwitchButton.h"

#include <QColor>
#include <QPainter>
#include <QPaintEvent>
#include <QRectF>

namespace KDEKeyCast {

SwitchButton::SwitchButton(QWidget *parent) : QAbstractButton(parent) {
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFixedSize(38, 22);
    setFocusPolicy(Qt::NoFocus);
}

void SwitchButton::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    // Track
    QColor trackColor =
        isChecked() ? QColor(61, 174, 233) : QColor(110, 114, 121);
    if (underMouse()) {
        trackColor =
            isChecked() ? QColor(79, 186, 237) : QColor(125, 129, 136);
    }

    QRectF trackRect(0.5, 0.5, width() - 1, height() - 1);
    p.setPen(Qt::NoPen);
    p.setBrush(trackColor);
    p.drawRoundedRect(trackRect, height() / 2.0, height() / 2.0);

    // Thumb shadow
    qreal thumbSize = height() - 4.0;
    qreal thumbY = 2.0;
    qreal thumbX =
        isChecked() ? width() - thumbSize - 2.0 : 2.0;

    QRectF shadowRect(thumbX, thumbY + 1.0, thumbSize, thumbSize);
    p.setBrush(QColor(0, 0, 0, 45));
    p.drawEllipse(shadowRect);

    // Thumb
    QRectF thumbRect(thumbX, thumbY, thumbSize, thumbSize);
    p.setBrush(QColor(255, 255, 255, 255));
    p.drawEllipse(thumbRect);
}

} // namespace KDEKeyCast
