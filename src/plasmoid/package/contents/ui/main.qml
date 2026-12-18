import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PlasmaComponents
import org.kde.plasma.plasmoid
import org.kde.keycast 1.0

PlasmoidItem {
    id: root

    Plasmoid.icon: "input-keyboard"
    toolTipMainText: "KDE KeyCast"
    toolTipSubText: adapter.connected
        ? "Keyboard and mouse visualizer"
        : "KDE KeyCast is not running"

    KeyCastDBusAdapter {
        id: adapter
    }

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
        Layout.preferredHeight: 490
        Layout.minimumWidth: 320
        Layout.minimumHeight: 490

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 8

            PlasmaComponents.Label {
                text: "KDE KeyCast"
                font.bold: true
                font.pointSize: 14
            }

            PlasmaComponents.Label {
                text: adapter.connected ? "Connected" : "Application unavailable"
                opacity: 0.7
            }

            PlasmaComponents.Label {
                visible: adapter.lastError.length > 0
                text: adapter.lastError
                wrapMode: Text.Wrap
                Layout.fillWidth: true
            }

            PlasmaComponents.Switch {
                text: "Compact mode"
                checked: adapter.state.compactMode ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("compactMode", checked)
            }

            PlasmaComponents.Switch {
                text: "Always on top"
                checked: adapter.state.alwaysOnTop ?? true
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("alwaysOnTop", checked)
            }

            PlasmaComponents.Switch {
                text: "Pause input"
                checked: adapter.state.pauseInput ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("pauseInput", checked)
            }

            PlasmaComponents.Switch {
                text: "Only shortcuts"
                checked: adapter.state.onlyShortcuts ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("onlyShortcuts", checked)
            }

            PlasmaComponents.Switch {
                text: "Click-through"
                checked: adapter.state.clickThrough ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("clickThrough", checked)
            }

            PlasmaComponents.Switch {
                text: "Hide keys"
                checked: adapter.state.hideKeys ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("hideKeys", checked)
            }

            PlasmaComponents.Switch {
                text: "Light mode"
                checked: adapter.state.lightMode ?? false
                enabled: adapter.connected
                Layout.fillWidth: true
                onToggled: adapter.setOption("lightMode", checked)
            }

            PlasmaComponents.Switch {
                text: "Mouse effect"
                checked: adapter.state.mouseEffectEnabled ?? false
                enabled: adapter.connected && (adapter.state.mouseEffectSupported ?? false)
                Layout.fillWidth: true
                onToggled: adapter.setOption("mouseEffectEnabled", checked)
            }

            PlasmaComponents.Label {
                text: "Display duration: " +
                      (durationSlider.value / 1000).toFixed(1) + " s"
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

            Item {
                Layout.fillHeight: true
            }
        }
    }
}
