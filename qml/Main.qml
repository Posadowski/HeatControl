
import QtQuick
import QtQuick.Window
import QtQuick.Controls
import HeatControl

ApplicationWindow {
    id: root

    Theme {
        id: appTheme
        darkMode: appSettings.darkMode
    }

    width: 900
    height: 600

    visible: true
    title: "HeatControl"
    color: appTheme.background

    StackView {
        id: stackView

        anchors.fill: parent

        initialItem: DashboardPage {
            theme: appTheme

            onOpenSettings: stackView.push(settingsPageComponent)
        }
    }

    Component {
        id: settingsPageComponent

        SettingsPage {
            theme: appTheme

            onBackRequested: stackView.pop()
        }
    }
}
