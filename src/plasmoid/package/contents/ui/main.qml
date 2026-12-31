import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.plasmoid
import org.kde.keycast 1.0

PlasmoidItem {
    id: root

    Plasmoid.icon: "keycast-symbolic"
    toolTipMainText: "KDE KeyCast"
    toolTipSubText: adapter.connected
        ? i18nc("Plasmoid", "Keyboard and mouse visualizer")
        : i18nc("Plasmoid", "KDE KeyCast is not running")

    KeyCastDBusAdapter {
        id: adapter

        onConnectedChanged: {
            if (connected)
                appletHeartbeat()
        }
    }

    Timer {
        interval: 5000
        repeat: true
        running: true
        onTriggered: adapter.appletHeartbeat()
    }

    Component.onCompleted: adapter.appletHeartbeat()

    compactRepresentation: MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton

        onClicked: root.expanded = !root.expanded

        Kirigami.Icon {
            anchors.fill: parent
            source: plasmoid.icon
        }
    }

    fullRepresentation: Item {
        Layout.preferredWidth: 320
        Layout.preferredHeight: 560
        Layout.minimumWidth: 320
        Layout.minimumHeight: 560

        PlasmaComponents.ScrollView {
            id: scrollView
            anchors.fill: parent
            clip: true
            contentWidth: availableWidth
            contentHeight: contentLayout.implicitHeight + 32

            ColumnLayout {
                id: contentLayout
                x: 16
                y: 16
                width: scrollView.availableWidth - 32
                spacing: 8

            PlasmaComponents.Label {
                text: "KDE KeyCast"
                font.bold: true
                font.pointSize: 14
            }

            PlasmaComponents.Label {
                text: adapter.connected ? i18nc("Plasmoid", "Connected") : i18nc("Plasmoid", "Application unavailable")
                opacity: 0.7
            }

            PlasmaComponents.Label {
                visible: adapter.lastError.length > 0
                text: adapter.lastError
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }

            PlasmaComponents.Switch {
                id: mainWindowSwitch
                text: i18nc("Plasmoid", "Show main window")
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setMainWindowVisible(checked)

                Binding {
                    target: mainWindowSwitch
                    property: "checked"
                    value: adapter.state.mainWindowVisible ?? false
                }
            }

            PlasmaComponents.Switch {
                text: i18nc("ContextMenu", "Compact mode")
                checked: adapter.state.compactMode ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("compactMode", checked)
            }

            PlasmaComponents.Switch {
                text: i18nc("ContextMenu", "Light mode")
                checked: adapter.state.lightMode ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("lightMode", checked)
            }

            PlasmaComponents.Switch {
                text: i18nc("ContextMenu", "Show mouse")
                visible: adapter.state.mouseEffectSupported ?? false
                checked: adapter.state.mouseEffectEnabled ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("mouseEffectEnabled", checked)
            }

            PlasmaComponents.Switch {
                text: i18nc("ContextMenu", "Hide keys")
                checked: adapter.state.hideKeys ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("hideKeys", checked)
            }

            PlasmaComponents.Switch {
                text: i18nc("ContextMenu", "Spotlight effect")
                checked: adapter.state.spotlightEffectEnabled ?? true
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("spotlightEffectEnabled", checked)
            }

            PlasmaComponents.Switch {
                text: i18nc("ContextMenu", "Only shortcuts")
                checked: adapter.state.onlyShortcuts ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("onlyShortcuts", checked)
            }

            PlasmaComponents.Switch {
                text: i18nc("ContextMenu", "Pause input")
                checked: adapter.state.pauseInput ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("pauseInput", checked)
            }

            PlasmaComponents.Switch {
                text: i18nc("ContextMenu", "Click-through")
                checked: adapter.state.clickThrough ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("clickThrough", checked)
            }

            PlasmaComponents.Switch {
                text: i18nc("ContextMenu", "Always on top")
                checked: adapter.state.alwaysOnTop ?? true
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("alwaysOnTop", checked)
            }

            PlasmaComponents.Label {
                text: i18nc("Plasmoid", "Display duration: %1 s",
                      (durationSlider.value / 1000).toFixed(1))
            }

            PlasmaComponents.Slider {
                id: durationSlider
                from: 500
                to: 5000
                stepSize: 100
                value: adapter.state.displayDurationMs ?? 1800
                enabled: adapter.connected
                Layout.fillWidth: true
                onMoved: adapter.setOption("displayDurationMs", Math.round(value))
            }

            PlasmaComponents.Button {
                text: i18nc("Plasmoid", "Quit KDE KeyCast")
                icon.name: "application-exit"
                enabled: adapter.connected
                Layout.fillWidth: true
                onClicked: adapter.quitApplication()
            }
            }
        }
    }
}
