/*
 * SPDX-FileCopyrightText: 2026 Marc G.
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

// ============================================================================
// 1. LIBRERÍAS ESTÁNDAR DE C++ Y DEL SISTEMA (Linux, Wayland, XKB, etc.)
// ============================================================================
#include <cerrno>
#include <cstring>
#include <functional>
#include <limits>
#include <sys/mman.h>
#include <unistd.h>
#include <xkbcommon/xkbcommon.h>

// ============================================================================
// 2. LIBRERÍAS DE QT (Esto le enseña a Clangd qué es QString antes de abrir tus
// archivos)
// ============================================================================
#include <QAbstractButton>
#include <QApplication>
#include <QColor>
#include <QContextMenuEvent>
#include <QCoreApplication>
#include <QCursor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QHash>
#include <QIcon>
#include <QLocale>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QRegularExpression>
#include <QHideEvent>
#include <QShowEvent>
#include <QSaveFile>
#include <QSet>
#include <QSlider>
#include <QStandardPaths>
#include <QDBusConnectionInterface>
#include <QTimer>
#include <QTranslator>
#include <QVector>
#include <QVariantMap>
#include <QWidget>
#include <QWidgetAction>
#include <QWindow>
#include <QtDBus/QtDBus>

// ============================================================================
// 3. TUS ARCHIVOS PROPIOS (Al ir al final, ya "heredan" el conocimiento de Qt)
// ============================================================================
#include "src/core/VisualEntry.h"
#include "src/core/VisualEntryManager.h"
#include "src/desktop/DesktopFileManager.h"
#include "src/input/InputEvent.h"
#include "src/input/KWinInputBackend.h"
#include "src/input/MouseWheelHandler.h"
#include "src/input/WheelDisplayFormatter.h"
#include "src/keyboard/ComposeSequence.h"
#include "src/keyboard/ComposeVisualHandler.h"
#include "src/keyboard/KeyCombinationHandler.h"
#include "src/keyboard/KeyDisplayFormatter.h"
#include "src/keyboard/ModifierKeyHelper.h"
#include "src/kwin/MouseEffect.h"
#include "src/mouse/WaylandPointer.h"
#include "src/settings/Settings.h"
#include "src/system/SystemKeyDisplayFormatter.h"
#include "src/system/SystemKeyMapper.h"
#include "src/system/SystemState.h"
#include "src/system/SystemStateDisplayUpdater.h"
#include "src/system/SystemStateMonitor.h"
#include "src/ui/AboutDialog.h"
#include "src/ui/CloseButtonRenderer.h"
#include "src/ui/ContextMenu.h"
#include "src/ui/DisplayDurationControl.h"
#include "src/ui/KeycapRenderer.h"
#include "src/ui/ShortcutHelpDialog.h"
#include "src/ui/StatusIndicatorProvider.h"
#include "src/ui/StatusIndicatorRenderer.h"
#include "src/ui/StatusToast.h"
#include "src/ui/SwitchButton.h"
#include "src/ui/VisibleEntryBuilder.h"
#include "src/ui/WindowGeometryHelper.h"
#include "src/wayland/WaylandConnection.h"
#include "src/wayland/WaylandEventDispatcher.h"
#include "src/wayland/WaylandKeyboard.h"
#include "src/xkb/XkbManager.h"

class KeyCast : public QWidget {

  Q_OBJECT

  Q_CLASSINFO("D-Bus Interface", "org.kde.KDEKeyCast")

public:
  KeyCast() {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_NoSystemBackground);
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    setAttribute(Qt::WA_TransparentForMouseEvents, false);

    setWindowFlags(Qt::FramelessWindowHint | Qt::Tool);

    setWindowTitle(QStringLiteral("KDE KeyCast"));

    compactMode = settings.compactMode();

    alwaysOnTop = settings.alwaysOnTop();

    displayDurationMs = settings.displayDurationMs();

    lightMode = settings.lightMode();

    updateApplicationIcon();

    hideKeys = settings.hideKeys();

    onlyShortcuts = settings.onlyShortcuts();

    spotlightEffectEnabled = settings.spotlightEffectEnabled();

    if (KDEKeyCast::MouseEffect::isSupported()) {
      const bool themeSynced = KDEKeyCast::MouseEffect::setDarkMode(!lightMode);

      const bool visibilitySynced = KDEKeyCast::MouseEffect::setVisualEnabled(
          settings.mouseEffectEnabled());

      const bool effectEnabled =
          themeSynced && visibilitySynced && KDEKeyCast::MouseEffect::enable();

      if (!effectEnabled) {
        qWarning() << "KDE KeyCast: could not initialize mouse effect";
      }
    } else {
      qWarning() << "KDE KeyCast: mouse effect is not supported";
    }

    QDBusConnection dbus = QDBusConnection::sessionBus();

    if (!dbus.registerService(QStringLiteral("org.kde.KDEKeyCast"))) {

      qWarning() << "KDE KeyCast: no se pudo registrar el servicio D-Bus";
    }

    if (!dbus.registerObject(QStringLiteral("/KDEKeyCast"), this,
                             QDBusConnection::ExportScriptableSlots |
                                 QDBusConnection::ExportScriptableSignals)) {

      qWarning() << "KDE KeyCast: no se pudo registrar el objeto D-Bus";
    }

    const int initialWidth = compactMode ? 300 : 400;

    setFixedSize(initialWidth, 106);

    waylandKeyboard.setKeymapCallback([this](uint32_t format, int fd,
                                             uint32_t size) {
      if (!WaylandKeyboard::isXkbV1Keymap(format)) {
        qWarning("KDE KeyCast: formato de keymap Wayland no soportado");

        ::close(fd);
        return;
      }

      if (size == 0) {
        qWarning("KDE KeyCast: keymap Wayland vacío");

        ::close(fd);
        return;
      }

      void *mapping = mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);

      if (mapping == MAP_FAILED) {
        qWarning("KDE KeyCast: mmap del keymap falló: %s",
                 std::strerror(errno));

        ::close(fd);
        return;
      }

      if (!xkb.loadKeymap(static_cast<const char *>(mapping))) {

        munmap(mapping, size);
        ::close(fd);

        qWarning() << "KDE KeyCast: no se pudo cargar el keymap XKB de Wayland";

        return;
      }

      munmap(mapping, size);
      ::close(fd);

      /*
       * Al cambiar el keymap debemos borrar nuestro estado físico
       * anterior. El siguiente evento volverá a construirlo.
       */
      pressedModifiers.clear();
      KDEKeyCast::KeyCombinationHandler::reset(
          combinationActive, currentCombination, currentCombinationKey);

      qDebug() << "KDE KeyCast: XKB keymap actualizado desde Wayland";
    });

    waylandKeyboard.setModifiersCallback(
        [this](uint32_t modsDepressed, uint32_t modsLatched,
               uint32_t modsLocked, uint32_t group) {
          if (!xkb.isReady())
            return;

          xkb.updateModifiers(modsDepressed, modsLatched, modsLocked, group);

          update();
        });

    setupWaylandKeyboard();

    const KDEKeyCast::InputBackend::EventHandler inputEventHandler =
        [this](const KDEKeyCast::InputEvent &event) {
          if (event.isKeyboard()) {
            handleKeyboardInputEvent(event);
            return;
          }

          if (event.isMouse()) {

            if (event.isWheel()) {
              addMouseWheel(event.keyName, event.wheelDelta);
              return;
            }

            if (event.action == KDEKeyCast::InputAction::Pressed &&
                !event.keyName.isEmpty()) {
              addMouseButton(event.keyName);
            }
          }
        };

    const bool kwinInputStarted = kwinInputBackend.start(inputEventHandler);

    if (kwinInputStarted) {
      qInfo() << "KDE KeyCast: usando backend nativo de KWin";
      waylandPointer.stop();
    } else {
      qCritical()
          << "KDE KeyCast: no se pudo iniciar el backend nativo de KWin";
    }

    timer.setInterval(16);

    connect(&timer, &QTimer::timeout, this, [this] {
      trimVisualQueue();
      update();
    });

    timer.start();

    /*
     * Sincronización del estado real de multimedia.
     *
     * 250 ms es suficientemente rápido para que el cambio sea
     * prácticamente inmediato y evita hacer consultas
     * continuamente.
     */
    mediaStateTimer.setInterval(250);

    connect(&mediaStateTimer, &QTimer::timeout, this,
            [this] { updateMediaState(); });

    updateMediaState();
    mediaStateTimer.start();

    show();

    if (!kwinInputStarted) {
      QTimer::singleShot(0, this, [this] {
        KDEKeyCast::StatusToast::showInputError(
            this, QCoreApplication::translate(
                      "StatusToast",
                      "Could not connect to the KWin input event source."));
      });
    }
  }

  ~KeyCast() {
    waylandPointer.stop();

    settings.setCompactMode(compactMode);

    settings.setAlwaysOnTop(alwaysOnTop);

    settings.setDisplayDurationMs(displayDurationMs);

    settings.setLightMode(lightMode);

    settings.setHideKeys(hideKeys);

    settings.setOnlyShortcuts(onlyShortcuts);

    // La preferencia visual se guarda al cambiar el interruptor.
    if (KDEKeyCast::MouseEffect::isEnabled()) {
      if (!KDEKeyCast::MouseEffect::disable()) {
        qWarning() << "KDE KeyCast: could not unload mouse effect";
      }
    }

    waylandEventDispatcher.stop();

    waylandKeyboard.stop();
  }
Q_SIGNALS:
  Q_SCRIPTABLE void stateChanged(const QVariantMap &state);

public slots:

  Q_SCRIPTABLE bool isAlwaysOnTop() const { return alwaysOnTop; }

  Q_SCRIPTABLE void setAlwaysOnTop(bool enabled) {
    if (alwaysOnTop == enabled) {
      return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.kglobalaccel"),
        QStringLiteral("/component/kwin"),
        QStringLiteral("org.kde.kglobalaccel.Component"),
        QStringLiteral("invokeShortcut"));

    message << QStringLiteral("kde-keycast-toggle-keep-above");

    const QDBusMessage reply = QDBusConnection::sessionBus().call(message);

    if (reply.type() == QDBusMessage::ErrorMessage) {
      qWarning() << "KDE KeyCast: could not invoke keep-above shortcut:"
                 << reply.errorMessage();
    }
  }

  Q_SCRIPTABLE void setPauseInput(bool enabled) {
    if (pauseInput == enabled) {
      return;
    }

    pauseInput = enabled;

    qDebug() << "KDE KeyCast: pause input =" << pauseInput;

    update();
    notifyStateChanged();
  }

  Q_SCRIPTABLE void setOnlyShortcuts(bool enabled) {
    if (onlyShortcuts == enabled) {
      return;
    }

    onlyShortcuts = enabled;

    /*
     * Al activar el modo eliminamos inmediatamente
     * las entradas individuales que ya estén visibles.
     *
     * Las combinaciones se conservan.
     */
    if (onlyShortcuts) {
      KDEKeyCast::VisualEntryManager::removeIndividualEntries(visualQueue);
    }

    settings.setOnlyShortcuts(onlyShortcuts);
    update();
    notifyStateChanged();
  }

  Q_SCRIPTABLE void setClickThrough(bool enabled) {
    if (clickThrough == enabled) {
      return;
    }

    clickThrough = enabled;

    if (windowHandle()) {
      windowHandle()->setFlag(Qt::WindowTransparentForInput, clickThrough);
    }

    qDebug() << "KDE KeyCast: click-through =" << clickThrough;

    update();
    notifyStateChanged();
  }

  Q_SCRIPTABLE void setDisplayDurationMs(qint64 value) {
    const qint64 boundedValue =
        value < 500 ? 500 : (value > 5000 ? 5000 : value);

    if (displayDurationMs == boundedValue) {
      return;
    }

    displayDurationMs = boundedValue;
    settings.setDisplayDurationMs(displayDurationMs);
    notifyStateChanged();
  }

  Q_SCRIPTABLE bool setMouseEffectEnabled(bool enabled) {
    if (!KDEKeyCast::MouseEffect::isSupported()) {
      return false;
    }

    if (settings.mouseEffectEnabled() == enabled) {
      return true;
    }

    const bool success =
        KDEKeyCast::MouseEffect::isEnabled() &&
        KDEKeyCast::MouseEffect::setVisualEnabled(enabled);

    if (!success) {
      qWarning() << "KDE KeyCast: could not change mouse visibility";
      return false;
    }

    settings.setMouseEffectEnabled(enabled);
    notifyStateChanged();
    return true;
  }

  Q_SCRIPTABLE void setHideKeys(bool enabled) {
    if (hideKeys == enabled) {
      return;
    }

    hideKeys = enabled;

    qDebug() << "KDE KeyCast: hide keys =" << hideKeys;

    update();
    notifyStateChanged();
  }

  Q_SCRIPTABLE void setSpotlightEffectEnabled(bool enabled) {
    if (spotlightEffectEnabled == enabled) {
      return;
    }

    spotlightEffectEnabled = enabled;

    if (!enabled) {
      for (VisualEntry &entry : visualQueue)
        entry.spotlight = false;
    }

    settings.setSpotlightEffectEnabled(spotlightEffectEnabled);

    qDebug() << "KDE KeyCast: spotlight effect =" << spotlightEffectEnabled;

    update();
    notifyStateChanged();
  }

  Q_SCRIPTABLE void setLightMode(bool enabled) {
    if (lightMode == enabled) {
      return;
    }

    lightMode = enabled;

    if (KDEKeyCast::MouseEffect::isEnabled()) {
      KDEKeyCast::MouseEffect::setDarkMode(!lightMode);
    }

    qDebug() << "KDE KeyCast: light mode =" << lightMode;

    updateApplicationIcon();
    update();
    notifyStateChanged();
  }

  Q_SCRIPTABLE void setCompactMode(bool enabled) {
    if (compactMode == enabled) {
      return;
    }

    compactMode = enabled;
    KDEKeyCast::WindowGeometryHelper::applyCompactMode(*this, compactMode);

    qDebug() << "KDE KeyCast: compact mode =" << compactMode
             << "width =" << (compactMode ? 300 : 400);

    update();
    notifyStateChanged();
  }

  Q_SCRIPTABLE void appletHeartbeat() {
    lastAppletHeartbeatMs = QDateTime::currentMSecsSinceEpoch();
  }

  Q_SCRIPTABLE void showMainWindow() {
    setMainWindowVisible(true);
  }

  Q_SCRIPTABLE void setMainWindowVisible(bool visible) {
    if (visible) {
      show();
      raise();
      activateWindow();
    } else {
      hide();
    }
  }

  Q_SCRIPTABLE void quitApplication() {
    QApplication::quit();
  }

  Q_SCRIPTABLE QVariantMap getState() const {
    const bool mouseEffectSupported =
        KDEKeyCast::MouseEffect::isSupported();

    return {
        {QStringLiteral("mainWindowVisible"), isVisible()},
        {QStringLiteral("compactMode"), compactMode},
        {QStringLiteral("lightMode"), lightMode},
        {QStringLiteral("hideKeys"), hideKeys},
        {QStringLiteral("spotlightEffectEnabled"), spotlightEffectEnabled},
        {QStringLiteral("onlyShortcuts"), onlyShortcuts},
        {QStringLiteral("alwaysOnTop"), alwaysOnTop},
        {QStringLiteral("pauseInput"), pauseInput},
        {QStringLiteral("clickThrough"), clickThrough},
        {QStringLiteral("displayDurationMs"), displayDurationMs},
        {QStringLiteral("mouseEffectSupported"), mouseEffectSupported},
        {QStringLiteral("mouseEffectEnabled"),
         mouseEffectSupported && settings.mouseEffectEnabled()}
    };
  }

  Q_SCRIPTABLE void setKeepAboveState(bool state) {
    if (alwaysOnTop == state) {
      return;
    }

    qDebug() << "KDE KeyCast: setKeepAboveState recibido =" << state;

    alwaysOnTop = state;

    settings.setAlwaysOnTop(alwaysOnTop);

    qDebug() << "KDE KeyCast: keepAbove =" << alwaysOnTop;

    update();
    notifyStateChanged();
  }

  QRect closeButtonHitRect() const { return QRect(width() - 30, 3, 24, 24); }

  void paintCloseButton(QPainter &p) {
    const QRectF rect(width() - 28, 5, 18, 18);
    KDEKeyCast::CloseButtonRenderer::paint(p, rect);
  }

protected:
  void mousePressEvent(QMouseEvent *event) override {
    if (event->button() == Qt::LeftButton) {

      if (closeButtonHitRect().contains(event->pos())) {
        if (isAppletAvailable()) {
          hide();
        } else {
          QApplication::quit();
        }
        event->accept();
        return;
      }

      if (windowHandle()) {

        if (windowHandle()->startSystemMove()) {
          event->accept();
          return;
        }
      }
    }

    QWidget::mousePressEvent(event);
  }

  void paintEvent(QPaintEvent *) override {
    QPainter p(this);

    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);

    // Fondo semitransparente del panel flotante.

    const QColor panelBackground =
        lightMode ? QColor(248, 249, 251, 145) : QColor(30, 32, 38, 145);

    const QColor panelBorder =
        lightMode ? QColor(0, 0, 0, 55) : QColor(255, 255, 255, 45);

    const QRectF panelRect = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);

    p.setPen(QPen(panelBorder, 1.0));
    p.setBrush(panelBackground);
    p.drawRoundedRect(panelRect, 16.0, 16.0);

    trimVisualQueue();

    paintCloseButton(p);

    paintStatusIndicators(p);

    if (visualQueue.isEmpty())
      return;

    QFont mainFont = QApplication::font();
    mainFont.setPixelSize(20);
    mainFont.setBold(true);

    const int spacing = 10;
    const int sideMargin = 12;
    const int boxHeight = 58;
    const int minimumBoxWidth = compactMode ? 42 : 46;

    const int top = (height() - boxHeight) / 2 - 2;

    const auto buildResult = KDEKeyCast::VisibleEntryBuilder::build(
        visualQueue, width(), compactMode, mainFont, minimumBoxWidth, spacing,
        sideMargin, [this](int linuxCode, const QString &primary) {
          return xkbSecondaryLegends(linuxCode, primary);
        });

    if (buildResult.entries.isEmpty())
      return;

    int x = (width() - buildResult.usedWidth) / 2;

    const qint64 now = QDateTime::currentMSecsSinceEpoch();

    /*
     * -----------------------------------------------------------
     * Paleta
     * -----------------------------------------------------------
     */

    const QColor secondaryColor =
        lightMode ? QColor(75, 78, 84, 185) : QColor(205, 207, 212, 185);
    /*
     * -----------------------------------------------------------
     * Keycaps
     * -----------------------------------------------------------
     */

    /*
     * -----------------------------------------------------------
     * Keycaps
     * -----------------------------------------------------------
     *
     * Las teclas individuales se dibujan como hasta ahora.
     *
     * Las combinaciones se representan como keycaps
     * independientes:
     *
     *     [ Ctrl ] + [ C ]
     *
     * en lugar de:
     *
     *     [ Ctrl + C ]
     *
     * El símbolo + queda fuera de las keycaps.
     */

    for (const KDEKeyCast::PreparedVisualEntry &draw : buildResult.entries) {

      const VisualEntry &entry = visualQueue[draw.index];

      qreal repeatBadgeX = x - 5;

      const qint64 age = now - entry.created;

      const qint64 remaining = entry.expires - now;

      qreal opacity = 1.0;

      if (age < 100) {

        opacity = qBound(0.0, age / 100.0, 1.0);

      } else if (remaining < 140) {

        opacity = qBound(0.0, remaining / 140.0, 1.0);
      }

      p.save();

      p.setOpacity(opacity);

      const qreal lift =
          age < 120 ? 3.0 * (1.0 - qBound(0.0, age / 120.0, 1.0)) : 0.0;

      /*
       * -------------------------------------------------------
       * Lambda común para dibujar una keycap (extraída a KeycapRenderer).
       * -------------------------------------------------------
       */

      /*
       * -------------------------------------------------------
       * COMBINACIÓN
       * -------------------------------------------------------
       */

      if (entry.combination && entry.keys.size() > 1) {

        QFontMetrics mainMetrics(mainFont);

        const QString separator = QStringLiteral("+");

        const int separatorWidth = mainMetrics.horizontalAdvance(separator);

        const int separatorGap = 8;

        QVector<QString> components;
        QVector<int> componentWidths;
        QVector<QStringList> componentLegends;

        int totalWidth = 0;

        for (int i = 0; i < entry.keys.size(); ++i) {

          const bool maskCombination =
              entry.keyboardEntry && entry.maskKeyboard;

          const QString component =
              maskCombination ? QStringLiteral("•") : draw.visualKeys.at(i);

          const int textWidth = mainMetrics.horizontalAdvance(component);

          const int componentWidth = qMax(minimumBoxWidth, textWidth + 28);

          components.append(component);
          componentWidths.append(componentWidth);

          QStringList legends;

          if (!entry.keySecondaryLegends.isEmpty() &&
              i < entry.keySecondaryLegends.size()) {

            const QString legend = entry.keySecondaryLegends.at(i);

            if (!legend.isEmpty())
              legends = legend.split(QStringLiteral("\n"), Qt::SkipEmptyParts);

          } else if (i < draw.keySecondary.size()) {

            const QString legend = draw.keySecondary.at(i);

            if (!legend.isEmpty())
              legends.append(legend);
          }

          componentLegends.append(legends);

          totalWidth += componentWidth;

          if (i + 1 < entry.keys.size()) {

            totalWidth += separatorGap * 2 + separatorWidth;
          }
        }

        const bool spotlightActive =
            entry.spotlight && spotlightEffectEnabled;

        const qreal spotlightProgress =
            qBound<qreal>(0.0, age / 450.0, 1.0);

        qreal spotlightScale = 1.0;
        const qreal spotlightScaleAmount =
            qMax<qreal>(0.0, draw.spotlightScale - 1.0);

        if (spotlightActive) {
          if (spotlightProgress < 0.22) {
            const qreal t = spotlightProgress / 0.22;
            const qreal eased = t * t * (3.0 - 2.0 * t);
            spotlightScale += spotlightScaleAmount * eased;
          } else {
            const qreal t = (spotlightProgress - 0.22) / 0.78;
            const qreal remaining = 1.0 - t;
            spotlightScale +=
                spotlightScaleAmount * remaining * remaining;
          }
        }

        const qreal contentX = x + (draw.width - totalWidth) / 2.0;
        const QRectF spotlightRect(contentX, top, totalWidth, boxHeight);

        p.save();

        const QColor spotlightGlowColor =
            lightMode ? QColor(23, 111, 168) : QColor(98, 213, 255);

        if (spotlightActive) {
          const QPointF center = spotlightRect.center();

          p.translate(center);
          p.scale(spotlightScale, spotlightScale);
          p.translate(-center);
        }

        qreal componentX = contentX;

        /*
         * Si por alguna razón el ancho calculado supera
         * ligeramente el espacio reservado, lo centramos
         * igualmente dentro de la entrada.
         */
        for (int i = 0; i < components.size(); ++i) {

          if (i == components.size() - 1)
            repeatBadgeX = componentX - 5;

          QRectF componentRect(componentX, top, componentWidths.at(i),
                               boxHeight);

          if (spotlightActive) {
            QColor keyGlow = spotlightGlowColor;
            keyGlow.setAlpha(qRound((lightMode ? 90.0 : 65.0) * (1.0 - spotlightProgress)));

            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(keyGlow, 6.0));
            p.drawRoundedRect(componentRect.adjusted(-3, -3, 3, 3), 13, 13);

            keyGlow.setAlpha(qRound((lightMode ? 125.0 : 90.0) * (1.0 - spotlightProgress)));
            p.setPen(QPen(keyGlow, 2.0));
            p.drawRoundedRect(componentRect.adjusted(-2, -2, 2, 2), 12, 12);
          }

          KDEKeyCast::KeycapRenderer::paint(p, componentRect, components.at(i),
                                            componentLegends.at(i), true,
                                            lightMode, lift, mainFont);

          componentX += componentWidths.at(i);

          if (i + 1 < components.size()) {

            /*
             * Separador +.
             */
            componentX += separatorGap;

            p.setFont(mainFont);

            QRectF plusRect(componentX, top, separatorWidth, boxHeight);

            if (spotlightActive) {
              QColor plusGlow = spotlightGlowColor;
              plusGlow.setAlpha(qRound((lightMode ? 65.0 : 45.0) * (1.0 - spotlightProgress)));
              p.setPen(plusGlow);
              p.drawText(plusRect.translated(-0.7, 0), Qt::AlignCenter,
                         separator);
              p.drawText(plusRect.translated(0.7, 0), Qt::AlignCenter,
                         separator);
            }

            p.setPen(secondaryColor);
            p.drawText(plusRect, Qt::AlignCenter, separator);

            componentX += separatorWidth + separatorGap;
          }
        }

        p.restore();

      } else {

        /*
         * ---------------------------------------------------
         * TECLA INDIVIDUAL
         * ---------------------------------------------------
         */

        QRectF r(x, top, draw.width, boxHeight);

        KDEKeyCast::KeycapRenderer::paint(p, r, draw.primary, draw.secondary,
                                          false, lightMode, lift, mainFont);
      }

      /*
       * -------------------------------------------------------
       * Burbuja de repetición
       * -------------------------------------------------------
       */

      if (entry.repeatCount > 1) {

        const QString countText = QStringLiteral("×%1").arg(entry.repeatCount);

        QFont badgeFont = QApplication::font();

        badgeFont.setPixelSize(11);
        badgeFont.setBold(true);

        QFontMetrics badgeMetrics(badgeFont);

        const int badgeWidth =
            qMax(24, badgeMetrics.horizontalAdvance(countText) + 12);

        const int badgeHeight = 19;

        const qreal badgeScale =
            age < 140 ? 1.0 + 0.18 * (1.0 - qBound(0.0, age / 140.0, 1.0))
                      : 1.0;

        const qreal scaledBadgeWidth = badgeWidth * badgeScale;

        const qreal scaledBadgeHeight = badgeHeight * badgeScale;

        QRectF badgeRect(repeatBadgeX, top - 7, scaledBadgeWidth,
                         scaledBadgeHeight);

        QRectF badgeShadow = badgeRect.adjusted(0, 2, 0, 3);

        p.setPen(Qt::NoPen);

        p.setBrush(QColor(0, 0, 0, 170));

        p.drawRoundedRect(badgeShadow, 8.5, 8.5);

        QLinearGradient badgeGradient(badgeRect.topLeft(),
                                      badgeRect.bottomLeft());

        badgeGradient.setColorAt(0.0, QColor(82, 84, 90, 245));

        badgeGradient.setColorAt(1.0, QColor(42, 44, 49, 245));

        p.setBrush(badgeGradient);

        p.drawRoundedRect(badgeRect, 8.5, 8.5);

        p.setBrush(Qt::NoBrush);

        p.setPen(QPen(QColor(255, 255, 255, 70), 1.0));

        p.drawRoundedRect(badgeRect.adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);

        p.setFont(badgeFont);

        p.setPen(QColor(248, 248, 250, 235));

        p.drawText(badgeRect, Qt::AlignCenter, countText);
      }

      p.restore();

      x += draw.width + spacing;
    }
  }

  void paintStatusIndicators(QPainter &p) {
    const bool xkbReady = xkb.isReady();

    const auto items = KDEKeyCast::StatusIndicatorProvider::collect(
        hideKeys, pauseInput, clickThrough, alwaysOnTop, onlyShortcuts,
        xkbReady, xkbReady && xkb.ledActive("Caps Lock"),
        xkbReady && xkb.ledActive("Num Lock"),
        xkbReady && xkb.ledActive("Scroll Lock"));

    KDEKeyCast::StatusIndicatorRenderer::paint(p, size(), items);
  }

  void contextMenuEvent(QContextMenuEvent *event) override;

  void showEvent(QShowEvent *event) override {
    QWidget::showEvent(event);
    notifyStateChanged();
  }

  void hideEvent(QHideEvent *event) override {
    QWidget::hideEvent(event);
    notifyStateChanged();
  }

private:
  bool isAppletAvailable() const {
    constexpr qint64 heartbeatTimeoutMs = 15000;
    return lastAppletHeartbeatMs > 0 &&
           QDateTime::currentMSecsSinceEpoch() - lastAppletHeartbeatMs <
               heartbeatTimeoutMs;
  }

  void notifyStateChanged() {
    Q_EMIT stateChanged(getState());
  }

  void showContextMenu(const QPoint &globalPos);
  KDEKeyCast::ContextMenuState getContextMenuState() const;
  KDEKeyCast::ContextMenu::Actions createContextMenuActions();
  /*
   * -----------------------------------------------------------
   * ESTADO REAL MULTIMEDIA
   * -----------------------------------------------------------
   *
   * El icono no representa simplemente la última tecla pulsada.
   * Se sincroniza con:
   *
   *   MPRIS -> PlaybackStatus
   *   PipeWire -> estado de mute del sink por defecto
   *
   * De esta forma también detectamos cambios hechos con el ratón,
   * botones del reproductor, auriculares, etc.
   */
  /*
   * -----------------------------------------------------------
   * ESTADOS REALES DEL SISTEMA
   * -----------------------------------------------------------
   *
   * Las tarjetas multimedia/hardware no dependen únicamente de
   * la última tecla pulsada. Consultamos el estado real:
   *
   *   MPRIS       -> reproducción / repeat / shuffle
   *   PipeWire    -> volumen / mute / micrófono
   *   NetworkMgr  -> Wi-Fi / WWAN
   *   BlueZ       -> Bluetooth
   *   rfkill      -> estado de radios
   *   backlight   -> brillo
   *   KWin        -> touchpad
   *
   * Esto permite que el overlay se actualice incluso cuando el
   * usuario cambia el estado desde Plasma, el reproductor, etc.
   */

  KDEKeyCast::SystemState systemState;
  KDEKeyCast::SystemStateMonitor systemStateMonitor;
  KDEKeyCast::DesktopFileManager desktopFileManager;

  QTimer mediaStateTimer;

  void updateMediaState() {
    systemStateMonitor.refresh(systemState);
    KDEKeyCast::SystemStateDisplayUpdater::update(systemState, visualQueue);
  }

private:
  // ---------------------------------------------------------------
  // Linux / XKB
  // ---------------------------------------------------------------

  /*
   * ---------------------------------------------------------------
   * Wayland keyboard
   * ---------------------------------------------------------------
   */

  bool handleComposeKey(int linuxKeyCode, const QString &visualName) {
    if (visualName.isEmpty())
      return false;

    if (!xkb.isReady())
      return false;

    const xkb_keysym_t keysym = xkb.keySym(linuxKeyCode);

    if (keysym == XKB_KEY_NoSymbol)
      return false;

    const ComposeResult status = xkb.feedComposeKey(keysym);

    if (status == ComposeResult::Ignored) {

      return false;
    }
    /*
     * -----------------------------------------------------------
     * COMPOSING
     * -----------------------------------------------------------
     */

    if (status == ComposeResult::Composing) {

      composeSequence.append(visualName,
                             xkbSecondaryLegends(linuxKeyCode, visualName));

      /*
       * Primera tecla de la composición.
       */
      if (composeSequence.size() == 1) {

        addKeyboardVisualEntry(QStringList{visualName}, false, linuxKeyCode);

        const int index = visualQueue.size() - 1;

        KDEKeyCast::ComposeVisualHandler::markPending(visualQueue, index);

        /*
         * Si Compose necesita más teclas,
         * no añadimos otra tarjeta todavía.
         */
      }

      update();

      return true;
    }

    /*
     * -----------------------------------------------------------
     * COMPOSED
     * -----------------------------------------------------------
     */

    if (status == ComposeResult::Composed) {

      composeSequence.append(visualName,
                             xkbSecondaryLegends(linuxKeyCode, visualName));

      const int index =
          KDEKeyCast::ComposeVisualHandler::findPendingEntry(visualQueue);

      /*
       * Ejemplo:
       *
       *     ´ + ´ -> ´
       *
       * La entrada pendiente ya representa ´.
       * addVisualEntry() se encargará de convertirla
       * en ´ ×2.
       */
      if (composeSequence.size() == 2 &&
          composeSequence.keys().at(0) == composeSequence.keys().at(1)) {

        KDEKeyCast::ComposeVisualHandler::clearPending(visualQueue, index);

        resetComposeSequence();

        addKeyboardVisualEntry(QStringList{visualName}, false, linuxKeyCode);

        update();

        return true;
      }

      /*
       * Composición real:
       *
       *     ´ + a -> á
       *
       * Visualmente queremos conservar la secuencia.
       */
      KDEKeyCast::ComposeVisualHandler::complete(
          visualQueue, index, composeSequence, displayDurationMs);

      resetComposeSequence();

      update();

      return true;
    }

    /*
     * -----------------------------------------------------------
     * CANCELLED
     * -----------------------------------------------------------
     */

    if (status == ComposeResult::Cancelled) {

      const int index =
          KDEKeyCast::ComposeVisualHandler::findPendingEntry(visualQueue);

      /*
       * La dead key deja de ser "pendiente".
       * Se conserva como pulsación normal.
       */
      KDEKeyCast::ComposeVisualHandler::cancel(visualQueue, index,
                                               displayDurationMs);

      resetComposeSequence();

      /*
       * La tecla que canceló la composición
       * vuelve al flujo normal.
       */
      return false;
    }

    return false;
  }

  void setupWaylandKeyboard() {
    if (!waylandConnection.connect())
      return;

    /*
     * Obtenemos el teclado del seat.
     */
    if (!waylandKeyboard.start(waylandConnection.seat())) {
      qWarning() << "KDE KeyCast: no se pudo obtener wl_keyboard";
      return;
    }

    if (!waylandPointer.start([this](const QString &keyName, bool pressed) {
          if (pressed)
            addMouseButton(keyName);
        })) {
      qWarning() << "Failed to initialise Wayland pointer";
    }

    /*
     * Segundo roundtrip:
     *
     * fuerza la llegada del keymap, modifiers iniciales y repeat
     * info.
     */
    if (!waylandConnection.roundtrip()) {

      qWarning("KDE KeyCast: fallo obteniendo el keymap Wayland");

      return;
    }

    /*
     * Procesamos futuras notificaciones Wayland sin bloquear
     * el event loop de Qt.
     */
    if (!waylandEventDispatcher.start(waylandConnection)) {
      qWarning("KDE KeyCast: no se pudo iniciar el dispatcher Wayland");
      return;
    }

    qDebug() << "KDE KeyCast: keymap XKB obtenido directamente de Wayland";
  }

  /*
   * ---------------------------------------------------------------
   * XKB state
   * ---------------------------------------------------------------
   */

  QStringList xkbSecondaryLegends(int linuxCode, const QString &primary) const {
    return xkb.secondaryLegends(linuxCode, primary, compactMode);
  }

  void resetComposeSequence() {
    xkb.resetComposeSequence();

    KDEKeyCast::ComposeVisualHandler::reset(composeSequence);
  }

  QString xkbDisplayName(int linuxCode, const QString &fallbackName) {
    if (!xkb.isReady() || linuxCode < 0)
      return KDEKeyCast::KeyDisplayFormatter::displayName(fallbackName);

    const QString result = xkb.displayName(linuxCode, fallbackName);

    if (!result.isEmpty() && result != fallbackName) {
      return result;
    }

    return KDEKeyCast::KeyDisplayFormatter::displayName(fallbackName);
  }

  void trimVisualQueue() { KDEKeyCast::VisualEntryManager::trim(visualQueue); }

  void addVisualEntry(const QStringList &keys, bool combination,
                      int linuxKeyCode = -1) {
    if (KDEKeyCast::VisualEntryManager::add(visualQueue, keys, combination,
                                            linuxKeyCode, pauseInput,
                                            onlyShortcuts, displayDurationMs)) {
      update();
    }
  }

  void addKeyboardVisualEntry(const QStringList &keys, bool combination,
                              int linuxKeyCode = -1) {
    if (KDEKeyCast::VisualEntryManager::addKeyboard(
            visualQueue, keys, combination, linuxKeyCode, pauseInput,
            onlyShortcuts, displayDurationMs, hideKeys)) {
      if (combination && spotlightEffectEnabled) {
        for (VisualEntry &entry : visualQueue)
          entry.spotlight = false;

        visualQueue.last().spotlight = true;
      }

      update();
    }
  }

  void addMouseButton(const QString &keyName) {
    const QString visualName =
        KDEKeyCast::KeyDisplayFormatter::displayName(keyName);

    QStringList keys = currentModifierNames();
    keys.append(visualName);

    const bool combination = keys.size() > 1;

    addVisualEntry(keys, combination);
  }

  void addMouseWheel(const QString &axisName, double axisValue) {

    const QStringList modifiers = currentModifierNames();
    const bool shiftPressed = modifiers.contains(QStringLiteral("Shift"));

    const QString label = KDEKeyCast::WheelDisplayFormatter::displayName(
        axisName, axisValue, shiftPressed, compactMode);

    if (label.isEmpty())
      return;

    qDebug() << "KDE KeyCast wheel:" << axisName << axisValue << label
             << "modifiers=" << modifiers;

    if (pauseInput)
      return;

    if (!modifiers.isEmpty()) {
      if (KDEKeyCast::MouseWheelHandler::handle(visualQueue, modifiers, label,
                                                displayDurationMs)) {
        update();
      }

      return;
    }

    addVisualEntry(QStringList{label}, false);

    qDebug() << "KDE KeyCast wheel:" << axisName << axisValue << label
             << "modifiers=" << modifiers;
  }

  void finishCombination() {
    const QStringList combination = KDEKeyCast::KeyCombinationHandler::finish(
        combinationActive, currentCombination, currentCombinationKey);

    if (combination.size() >= 2)
      addKeyboardVisualEntry(combination, true);
  }

  QStringList currentModifierNames() const {
    return KDEKeyCast::ModifierKeyHelper::currentModifierNames(
        pressedModifiers);
  }

  bool hasNonShiftModifier() const {
    return KDEKeyCast::ModifierKeyHelper::hasNonShiftModifier(pressedModifiers);
  }

  bool isShiftOnlyTextKey(const QString &visualName) const {
    return KDEKeyCast::KeyDisplayFormatter::isShiftOnlyTextKey(visualName);
  }

  void startCombinationIfNeeded() {
    KDEKeyCast::KeyCombinationHandler::startIfNeeded(
        combinationActive, currentCombination, currentCombinationKey,
        currentModifierNames());
  }

  /*
   * ---------------------------------------------------------------
   * KWin native input
   * ---------------------------------------------------------------
   */

  void handleKeyboardInputEvent(const KDEKeyCast::InputEvent &event) {
    const QString &keyName = event.keyName;

    const int linuxKeyCode = event.linuxCode;

    const bool pressed = event.action == KDEKeyCast::InputAction::Pressed;

    const bool released = event.action == KDEKeyCast::InputAction::Released;

    if (!pressed && !released)
      return;

    const bool modifier = KDEKeyCast::KeyDisplayFormatter::isModifier(keyName);

    /*
     * -----------------------------------------------------------
     * ATAJOS DE CONFIGURACIÓN
     * -----------------------------------------------------------
     */

    if (pressed && keyName == QStringLiteral("KEY_M") &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTCTRL")) &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTSHIFT")) &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTALT"))) {

      toggleCompactMode();
    }

    if (pressed && keyName == QStringLiteral("KEY_H") &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTCTRL")) &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTSHIFT")) &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTALT"))) {

      toggleHideKeys();
    }

    if (pressed && keyName == QStringLiteral("KEY_P") &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTCTRL")) &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTSHIFT")) &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTALT"))) {

      togglePauseInput();
    }

    if (pressed && keyName == QStringLiteral("KEY_C") &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTCTRL")) &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTSHIFT")) &&
        pressedModifiers.contains(QStringLiteral("KEY_LEFTALT"))) {

      toggleClickThrough();
    }

    const bool shift = keyName == QStringLiteral("KEY_LEFTSHIFT") ||
                       keyName == QStringLiteral("KEY_RIGHTSHIFT");

    const bool shiftActive =
        pressedModifiers.contains(QStringLiteral("KEY_LEFTSHIFT")) ||
        pressedModifiers.contains(QStringLiteral("KEY_RIGHTSHIFT"));

    /*
     * -----------------------------------------------------------
     * PRESS
     * -----------------------------------------------------------
     */

    if (pressed) {

      /*
       * Primero actualizamos XKB.
       */
      xkb.updateKey(linuxKeyCode, true);

      /*
       * -------------------------------------------------------
       * MODIFICADOR
       * -------------------------------------------------------
       */

      if (modifier) {

        pressedModifiers.insert(keyName);

        /*
         * Shift por sí solo no genera tarjeta.
         */
        if (shift && !hasNonShiftModifier()) {

          update();
          return;
        }

        /*
         * Ctrl / Alt / AltGr / Meta empiezan
         * una combinación.
         */
        if (hasNonShiftModifier()) {

          startCombinationIfNeeded();

          currentCombination = currentModifierNames();

          update();
          return;
        }
      }

      /*
       * -------------------------------------------------------
       * TECLA NORMAL
       * -------------------------------------------------------
       */

      const QString name = xkbDisplayName(linuxKeyCode, keyName);

      QString visualName =
          name.isEmpty() ? KDEKeyCast::KeyDisplayFormatter::displayName(keyName)
                         : name;

      /*
       * -------------------------------------------------------
       * XKB COMPOSE / DEAD KEYS
       * -------------------------------------------------------
       */

      if (!modifier && !hasNonShiftModifier()) {

        if (handleComposeKey(linuxKeyCode, visualName)) {

          return;
        }
      }

      /*
       * -------------------------------------------------------
       * SHIFT + TEXTO
       * -------------------------------------------------------
       */

      if (shift && !hasNonShiftModifier() && isShiftOnlyTextKey(visualName)) {

        addKeyboardVisualEntry(QStringList{visualName}, false);

        return;
      }

      /*
       * -------------------------------------------------------
       * SHIFT + TECLA ESPECIAL
       * -------------------------------------------------------
       */

      if (shiftActive && !isShiftOnlyTextKey(visualName)) {

        startCombinationIfNeeded();

        currentCombination = currentModifierNames();

        /*
         * Si Shift es el único modificador,
         * lo añadimos explícitamente.
         */
        if (!hasNonShiftModifier() &&
            !currentCombination.contains(QStringLiteral("Shift"))) {

          currentCombination.prepend(QStringLiteral("Shift"));
        }

        KDEKeyCast::KeyCombinationHandler::setCurrentKey(
            currentCombination, currentCombinationKey, visualName);

        update();
        return;
      }

      /*
       * -------------------------------------------------------
       * CTRL / ALT / ALTGR / META + TECLA
       * -------------------------------------------------------
       */

      if (hasNonShiftModifier()) {

        startCombinationIfNeeded();

        currentCombination = currentModifierNames();

        KDEKeyCast::KeyCombinationHandler::setCurrentKey(
            currentCombination, currentCombinationKey, visualName);

        update();
        return;
      }

      const auto systemKeyType =
          KDEKeyCast::SystemKeyMapper::typeForLinuxCode(linuxKeyCode);

      if (systemKeyType != KDEKeyCast::SystemKeyType::Unknown) {
        updateMediaState();

        const QStringList visual =
            KDEKeyCast::SystemKeyDisplayFormatter::format(systemKeyType,
                                                          systemState);

        if (!visual.isEmpty()) {
          addVisualEntry(visual, false, linuxKeyCode);
          return;
        }
      }

      /*
       * -------------------------------------------------------
       * TECLA NORMAL SIN MODIFICADORES
       * -------------------------------------------------------
       */

      addKeyboardVisualEntry(QStringList{visualName}, false, linuxKeyCode);

      return;
    }

    /*
     * -----------------------------------------------------------
     * RELEASE
     * -----------------------------------------------------------
     */

    if (released) {

      /*
       * -------------------------------------------------------
       * MODIFICADOR
       * -------------------------------------------------------
       */

      if (modifier) {

        /*
         * Primero actualizamos XKB.
         */
        xkb.updateKey(linuxKeyCode, false);

        /*
         * Después retiramos el modificador físico.
         */
        pressedModifiers.remove(keyName);

        if (keyName == QStringLiteral("KEY_LEFTSHIFT") ||
            keyName == QStringLiteral("KEY_RIGHTSHIFT")) {

          for (int i = visualQueue.size() - 1; i >= 0; --i) {

            const VisualEntry &entry = visualQueue[i];

            if (!entry.combination || entry.keys.size() != 2 ||
                entry.keys.at(0) != QStringLiteral("Shift")) {

              continue;
            }

            const QString wheel = entry.keys.at(1);

            if (wheel.startsWith(QStringLiteral("Wheel ")) ||
                wheel.startsWith(QStringLiteral("◎"))) {

              visualQueue.remove(i);
              break;
            }
          }

          update();
        }

        /*
         * Si todavía queda algún modificador,
         * mantenemos la combinación activa.
         */
        if (combinationActive && !pressedModifiers.isEmpty()) {

          update();
          return;
        }

        /*
         * Ya no queda ningún modificador:
         * cerramos la combinación.
         */
        if (combinationActive && pressedModifiers.isEmpty()) {

          finishCombination();
        }

        update();
        return;
      }

      /*
       * -------------------------------------------------------
       * TECLA NORMAL
       * -------------------------------------------------------
       *
       * No mostramos nada al liberar una tecla.
       * Actualizamos XKB para mantener el estado correcto.
       */

      xkb.updateKey(linuxKeyCode, false);

      update();
      return;
    }
  }

  void addDisplayDurationAction(QMenu &menu) {
    auto *action = KDEKeyCast::DisplayDurationControl::createAction(
        menu, displayDurationMs, lightMode,
        [this](qint64 value) { setDisplayDurationMs(value); });

    menu.addAction(action);
  }

  void toggleAlwaysOnTop() {
    setAlwaysOnTop(!alwaysOnTop);
  }

  void toggleCompactMode() {
    setCompactMode(!compactMode);
  }

  void toggleLightMode() {
    setLightMode(!lightMode);
  }

  void toggleHideKeys() {
    setHideKeys(!hideKeys);
  }

  void togglePauseInput() {
    setPauseInput(!pauseInput);
  }

  void toggleClickThrough() {
    setClickThrough(!clickThrough);
  }

  void toggleOnlyShortcuts() {
    setOnlyShortcuts(!onlyShortcuts);
  }

  void toggleSpotlightEffect() {
    setSpotlightEffectEnabled(!spotlightEffectEnabled);
  }

  void showShortcutHelp() {
    ShortcutHelpDialog dialog(this);
    dialog.exec();
  }

  void showAbout() {
    AboutDialog dialog(this);
    dialog.exec();
  }

  void updateApplicationIcon() {
    const bool light = lightMode;

    const QString iconName = light ? QStringLiteral("keycast-light")
                                   : QStringLiteral("keycast-dark");

    const QIcon icon(light ? QStringLiteral(":/icons/keycast-light.svg")
                           : QStringLiteral(":/icons/keycast-dark.svg"));

    setWindowIcon(icon);
    QApplication::setWindowIcon(icon);

    desktopFileManager.updateDesktopFileIcon(iconName);
  }

  /*
   * ---------------------------------------------------------------
   * Members
   * ---------------------------------------------------------------
   */

  WaylandConnection waylandConnection;

  WaylandKeyboard waylandKeyboard;
  WaylandPointer waylandPointer;

  WaylandEventDispatcher waylandEventDispatcher;

  XkbManager xkb;

  KDEKeyCast::ComposeSequence composeSequence;

  KDEKeyCast::KWinInputBackend kwinInputBackend;

  KDEKeyCast::Settings settings;

  QTimer timer;

  QVector<VisualEntry> visualQueue;

  qint64 lastAppletHeartbeatMs = 0;

  bool combinationActive = false;
  QStringList currentCombination;
  QString currentCombinationKey;

  QSet<QString> pressedModifiers;

  bool compactMode = false;
  bool alwaysOnTop = true;
  bool lightMode = false;
  bool hideKeys = false;
  bool spotlightEffectEnabled = true;
  bool pauseInput = false;
  bool clickThrough = false;
  qint64 displayDurationMs = 1800;
  bool onlyShortcuts = false;
};

void KeyCast::contextMenuEvent(QContextMenuEvent *event) {
  showContextMenu(event->globalPos());
}

KDEKeyCast::ContextMenuState KeyCast::getContextMenuState() const {
  KDEKeyCast::ContextMenuState state;

  state.compactMode = compactMode;
  state.lightMode = lightMode;
  state.hideKeys = hideKeys;
  state.onlyShortcuts = onlyShortcuts;
  state.spotlightEffectEnabled = spotlightEffectEnabled;
  state.pauseInput = pauseInput;
  state.clickThrough = clickThrough;
  state.alwaysOnTop = alwaysOnTop;

  state.mouseEffectSupported = KDEKeyCast::MouseEffect::isSupported();
  state.mouseEffectEnabled =
      state.mouseEffectSupported && settings.mouseEffectEnabled();

  return state;
}

KDEKeyCast::ContextMenu::Actions KeyCast::createContextMenuActions() {
  KDEKeyCast::ContextMenu::Actions actions;

  actions.toggleCompactMode = [this]() { toggleCompactMode(); };
  actions.toggleLightMode = [this]() { toggleLightMode(); };
  actions.toggleHideKeys = [this]() { toggleHideKeys(); };
  actions.toggleOnlyShortcuts = [this]() { toggleOnlyShortcuts(); };
  actions.toggleSpotlightEffect = [this]() { toggleSpotlightEffect(); };
  actions.togglePauseInput = [this]() { togglePauseInput(); };
  actions.toggleClickThrough = [this]() { toggleClickThrough(); };
  actions.toggleAlwaysOnTop = [this]() { toggleAlwaysOnTop(); };

  actions.toggleMouseEffect = [this]() {
    setMouseEffectEnabled(!settings.mouseEffectEnabled());
  };

  actions.addDisplayDuration = [this](QMenu &menu) {
    addDisplayDurationAction(menu);
  };

  actions.showShortcutHelp = [this]() { showShortcutHelp(); };
  actions.showAbout = [this]() { showAbout(); };
  actions.quit = []() { QApplication::quit(); };

  return actions;
}

void KeyCast::showContextMenu(const QPoint &globalPos) {
  const auto state = getContextMenuState();
  const auto actions = createContextMenuActions();

  KDEKeyCast::ContextMenu::exec(this, globalPos, state, actions);
}

/*
 * ---------------------------------------------------------------
 * Wayland listener definitions
 * ---------------------------------------------------------------
 */

int main(int argc, char **argv) {
  QApplication app(argc, argv);

  QTranslator translator;

  const QString installedTranslationsPath =
      QDir(QCoreApplication::applicationDirPath())
          .filePath("../share/kde-keycast/translations");

  const QString developmentTranslationsPath =
      QDir(QCoreApplication::applicationDirPath()).filePath("translations");

  if (translator.load(QLocale::system(), "kde-keycast", "_",
                      installedTranslationsPath) ||
      translator.load(QLocale::system(), "kde-keycast", "_",
                      developmentTranslationsPath)) {
    app.installTranslator(&translator);
  }

  app.setQuitOnLastWindowClosed(false);

  app.setApplicationName(QStringLiteral("kde-keycast"));

  app.setApplicationDisplayName(QStringLiteral("KDE KeyCast"));

  app.setDesktopFileName(QStringLiteral("kde-keycast"));

  KDEKeyCast::Settings settings;

  KeyCast window;

  return app.exec();
}
#include "main.moc"
