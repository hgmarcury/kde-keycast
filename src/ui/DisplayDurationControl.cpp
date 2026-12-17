/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "DisplayDurationControl.h"

#include <QColor>
#include <QCoreApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QSlider>
#include <QWidget>
#include <QWidgetAction>

namespace KDEKeyCast {

QWidgetAction *DisplayDurationControl::createAction(
    QMenu &menu, qint64 initialDurationMs, bool lightMode,
    const std::function<void(qint64)> &onDurationChanged) {

  auto *action = new QWidgetAction(&menu);

  auto *container = new QWidget(&menu);
  auto *layout = new QHBoxLayout(container);

  layout->setContentsMargins(10, 2, 10, 2);
  layout->setSpacing(8);

  auto *label = new QLabel(QCoreApplication::translate("KeyCast", "Display duration"), container);
  auto *slider = new QSlider(Qt::Horizontal, container);
  auto *valueLabel = new QLabel(container);

  /*
   * 5..50 = 0.5..5.0 segundos.
   */
  slider->setRange(5, 50);
  slider->setValue(static_cast<int>(initialDurationMs / 100));
  slider->setFixedWidth(92);

  valueLabel->setFixedWidth(34);
  valueLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

  auto updateValue = [slider, valueLabel]() {
    const double seconds = slider->value() / 10.0;
    valueLabel->setText(
        QStringLiteral("%1 s").arg(seconds, 0, 'f', 1));
  };

  updateValue();

  /*
   * Mismo lenguaje visual que nuestros switches.
   */
  const QColor track =
      lightMode ? QColor(205, 208, 213) : QColor(68, 71, 78);

  const QColor active =
      lightMode ? QColor(70, 72, 78) : QColor(220, 222, 226);

  const QColor handle =
      lightMode ? QColor(45, 47, 52) : QColor(245, 246, 248);

  slider->setStyleSheet(
      QString("QSlider::groove:horizontal {"
              " height: 4px;"
              " background: %1;"
              " border-radius: 2px;"
              "}"
              "QSlider::sub-page:horizontal {"
              " background: %2;"
              " border-radius: 2px;"
              "}"
              "QSlider::add-page:horizontal {"
              " background: %1;"
              " border-radius: 2px;"
              "}"
              "QSlider::handle:horizontal {"
              " width: 12px;"
              " height: 12px;"
              " margin: -4px 0;"
              " border-radius: 6px;"
              " background: %3;"
              "}")
          .arg(track.name(), active.name(), handle.name()));

  QObject::connect(slider, &QSlider::valueChanged, container,
                   [updateValue, onDurationChanged](int value) {
                     const qint64 durationMs =
                         static_cast<qint64>(value) * 100;

                     updateValue();

                     if (onDurationChanged)
                       onDurationChanged(durationMs);
                   });

  layout->addWidget(label);
  layout->addWidget(slider);
  layout->addWidget(valueLabel);

  action->setDefaultWidget(container);

  return action;
}

} // namespace KDEKeyCast
