/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "ContextMenu.h"

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QCoreApplication>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QPainter>
#include <QPointer>
#include <QSignalBlocker>
#include <memory>
#include <QWidget>
#include <QWidgetAction>

namespace KDEKeyCast {

namespace {

class SwitchButton : public QAbstractButton {
public:
  explicit SwitchButton(QWidget *parent = nullptr) : QAbstractButton(parent) {
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setFixedSize(38, 22);
    setFocusPolicy(Qt::NoFocus);
  }

protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);

    p.setRenderHint(QPainter::Antialiasing, true);

    QColor trackColor =
        isChecked() ? QColor(61, 174, 233) : QColor(110, 114, 121);

    if (underMouse()) {
      trackColor = isChecked() ? QColor(79, 186, 237) : QColor(125, 129, 136);
    }

    const QRectF trackRect(0.5, 0.5, width() - 1.0, height() - 1.0);

    p.setPen(Qt::NoPen);
    p.setBrush(trackColor);

    p.drawRoundedRect(trackRect, height() / 2.0, height() / 2.0);

    const qreal thumbSize = height() - 4.0;

    const qreal thumbY = 2.0;

    const qreal thumbX = isChecked() ? width() - thumbSize - 2.0 : 2.0;

    const QRectF shadowRect(thumbX, thumbY + 1.0, thumbSize, thumbSize);

    p.setBrush(QColor(0, 0, 0, 45));

    p.drawEllipse(shadowRect);

    const QRectF thumbRect(thumbX, thumbY, thumbSize, thumbSize);

    p.setBrush(QColor(255, 255, 255, 255));

    p.drawEllipse(thumbRect);
  }
};

SwitchButton *addSwitchAction(QMenu &menu, const QString &text, bool checked,
                               const std::function<void(bool)> &onToggled) {
  auto *action = new QWidgetAction(&menu);

  auto *row = new QWidget(&menu);

  auto *layout = new QHBoxLayout(row);

  layout->setContentsMargins(8, 3, 8, 3);

  auto *label = new QLabel(text, row);

  auto *button = new SwitchButton(row);

  button->setChecked(checked);

  QObject::connect(button, &QAbstractButton::toggled, row, onToggled);

  layout->addWidget(label, 1);

  layout->addWidget(button);

  action->setDefaultWidget(row);

  menu.addAction(action);

  return button;
}

} // namespace

QMenu *ContextMenu::create(
    QWidget *parent,
    std::function<ContextMenuState()> stateProvider,
    const Actions &actions) {

  if (!stateProvider)
    stateProvider = []() { return ContextMenuState{}; };

  auto *menu = new QMenu(parent);
  const ContextMenuState state = stateProvider();

  QPointer<SwitchButton> compactButton = addSwitchAction(
      *menu, QCoreApplication::translate("ContextMenu", "Compact mode"),
      state.compactMode, [callback = actions.toggleCompactMode](bool) {
        if (callback)
          callback();
      });

  QPointer<SwitchButton> lightButton = addSwitchAction(
      *menu, QCoreApplication::translate("ContextMenu", "Light mode"),
      state.lightMode, [callback = actions.toggleLightMode](bool) {
        if (callback)
          callback();
      });

  QPointer<SwitchButton> mouseButton;
  if (state.mouseEffectSupported) {
    mouseButton = addSwitchAction(
        *menu, QCoreApplication::translate("ContextMenu", "Show mouse"),
        state.mouseEffectEnabled, [callback = actions.toggleMouseEffect](bool) {
          if (callback)
            callback();
        });
  }

  QPointer<SwitchButton> hideKeysButton = addSwitchAction(
      *menu, QCoreApplication::translate("ContextMenu", "Hide keys"),
      state.hideKeys, [callback = actions.toggleHideKeys](bool) {
        if (callback)
          callback();
      });

  QPointer<SwitchButton> spotlightButton = addSwitchAction(
      *menu, QCoreApplication::translate("ContextMenu", "Spotlight effect"),
      state.spotlightEffectEnabled,
      [callback = actions.toggleSpotlightEffect](bool) {
        if (callback)
          callback();
      });

  QPointer<SwitchButton> shortcutsButton = addSwitchAction(
      *menu, QCoreApplication::translate("ContextMenu", "Only shortcuts"),
      state.onlyShortcuts, [callback = actions.toggleOnlyShortcuts](bool) {
        if (callback)
          callback();
      });

  QPointer<SwitchButton> pauseButton = addSwitchAction(
      *menu, QCoreApplication::translate("ContextMenu", "Pause input"),
      state.pauseInput, [callback = actions.togglePauseInput](bool) {
        if (callback)
          callback();
      });

  QPointer<SwitchButton> clickThroughButton = addSwitchAction(
      *menu, QCoreApplication::translate("ContextMenu", "Click-through"),
      state.clickThrough, [callback = actions.toggleClickThrough](bool) {
        if (callback)
          callback();
      });

  QPointer<SwitchButton> alwaysOnTopButton = addSwitchAction(
      *menu, QCoreApplication::translate("ContextMenu", "Always on top"),
      state.alwaysOnTop, [callback = actions.toggleAlwaysOnTop](bool) {
        if (callback)
          callback();
      });

  if (actions.addDisplayDuration)
    actions.addDisplayDuration(*menu);

  menu->addSeparator();

  QAction *shortcutsAction = menu->addAction(
      QCoreApplication::translate("ContextMenu", "Keyboard shortcuts"));

  QObject::connect(shortcutsAction, &QAction::triggered, menu,
                   [callback = actions.showShortcutHelp]() {
                     if (callback)
                       callback();
                   });

  QAction *aboutAction = menu->addAction(
      QCoreApplication::translate("ContextMenu", "About KDE KeyCast"));

  QObject::connect(aboutAction, &QAction::triggered, menu,
                   [callback = actions.showAbout]() {
                     if (callback)
                       callback();
                   });

  menu->addSeparator();

  QAction *quitAction =
      menu->addAction(QCoreApplication::translate("ContextMenu", "Quit"));

  QObject::connect(quitAction, &QAction::triggered, menu,
                   [callback = actions.quit]() {
                     if (callback)
                       callback();
                   });

  QObject::connect(
      menu, &QMenu::aboutToShow, menu,
      [stateProvider, compactButton, lightButton, mouseButton,
       hideKeysButton, shortcutsButton, spotlightButton, pauseButton,
      clickThroughButton,
       alwaysOnTopButton]() {
        const ContextMenuState current = stateProvider();

        if (compactButton) {
          const QSignalBlocker blocker(compactButton);
          compactButton->setChecked(current.compactMode);
        }
        if (lightButton) {
          const QSignalBlocker blocker(lightButton);
          lightButton->setChecked(current.lightMode);
        }
        if (mouseButton) {
          const QSignalBlocker blocker(mouseButton);
          mouseButton->setChecked(current.mouseEffectEnabled);
        }
        if (hideKeysButton) {
          const QSignalBlocker blocker(hideKeysButton);
          hideKeysButton->setChecked(current.hideKeys);
        }
        if (spotlightButton) {
          const QSignalBlocker blocker(spotlightButton);
          spotlightButton->setChecked(current.spotlightEffectEnabled);
        }
        if (shortcutsButton) {
          const QSignalBlocker blocker(shortcutsButton);
          shortcutsButton->setChecked(current.onlyShortcuts);
        }
        if (pauseButton) {
          const QSignalBlocker blocker(pauseButton);
          pauseButton->setChecked(current.pauseInput);
        }
        if (clickThroughButton) {
          const QSignalBlocker blocker(clickThroughButton);
          clickThroughButton->setChecked(current.clickThrough);
        }
        if (alwaysOnTopButton) {
          const QSignalBlocker blocker(alwaysOnTopButton);
          alwaysOnTopButton->setChecked(current.alwaysOnTop);
        }
      });

  return menu;
}

void ContextMenu::exec(QWidget *parent, const QPoint &globalPos,
                       const ContextMenuState &state, const Actions &actions) {
  std::unique_ptr<QMenu> menu(
      create(parent, [state]() { return state; }, actions));
  menu->exec(globalPos);
}

} // namespace KDEKeyCast
