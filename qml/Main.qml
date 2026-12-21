
import QtQuick
import QtQuick.Window
import QtQuick.Controls

Window {
    id: root
    Theme {
        id: theme
        darkMode: appSettings.darkMode
    }
    width: 900
    height: 600

    visible: true
    title: "HeatControl"
    color: theme.background

    Flickable {
        id: flickable

        anchors.fill: parent

        clip: true
        contentWidth: width
        contentHeight: contentColumn.implicitHeight

        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: contentColumn

            Button {
                width: Math.min(parent.width * 0.85, 360)
                height: 48
                anchors.horizontalCenter: parent.horizontalCenter

                text: theme.darkMode ? "Włącz jasny motyw" : "Włącz ciemny motyw"

                background: Rectangle {
                    color: theme.buttonBackground
                    border.color: theme.buttonBorder
                    radius: 8
                }

                contentItem: Text {
                    text: parent.text
                    font: parent.font
                    color: theme.buttonText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                onClicked: appSettings.darkMode = !appSettings.darkMode
            }

            width: Math.min(flickable.width, 650)
            x: (flickable.width - width) / 2

            spacing: Math.max(12, Math.min(20, width * 0.035))

            Item {
                width: 1
                height: 12
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: !appController.statusAvailable ? "Oczekiwanie na dane…"
                      : appController.statusStale ? "Brak aktualizacji"
                      : "Połączono"

                color: !appController.statusAvailable ? theme.text
                       : appController.statusStale ? theme.warning
                       : theme.success

                font.pixelSize: Math.max(18, Math.min(26, root.width * 0.06))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: appController.temperatureValid
                      ? "Temperatura: " + appController.temperature.toFixed(2) + " °C"
                      : "Temperatura: brak prawidłowego pomiaru"

                color: theme.text
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap

                visible: appController.statusAvailable
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: "Zadana temperatura: " +
                      appController.targetTemperature.toFixed(2) + " °C"

                color: theme.text
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap

                visible: appController.statusAvailable
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: "Grzałka jest: " +
                      (appController.heaterEnabled ? "Włączona" : "Wyłączona")

                color: theme.text
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap

                visible: appController.statusAvailable
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: "Sensor: " +
                      (appController.sensorOk ? "Sprawny" : "Błąd")

                color: theme.text
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap

                visible: appController.statusAvailable
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: appController.errorMessage

                color: theme.error
                font.pixelSize: 16
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            Button {
                id: requestButton

                width: Math.min(parent.width * 0.85, 360)
                height: 48
                anchors.horizontalCenter: parent.horizontalCenter

                text: "Odczytaj status"
                background: Rectangle {
                    color: theme.buttonBackground
                    border.color: theme.buttonBorder
                    radius: 8
                }
                contentItem: Text {
                    text: requestButton.text
                    font: requestButton.font
                    color: theme.buttonText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                onClicked: appController.requestStatus()
            }

            Button {
                id: monitoringButton

                width: Math.min(parent.width * 0.85, 360)
                height: 48
                anchors.horizontalCenter: parent.horizontalCenter

                text: (appController.monitoring ? "Zatrzymaj" : "Wznów")
                      + " monitorowanie"
                background: Rectangle {
                    color: theme.buttonBackground
                    border.color: theme.buttonBorder
                    radius: 8
                }
                contentItem: Text {
                    text: monitoringButton.text
                    font: monitoringButton.font
                    color: theme.buttonText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                onClicked: {
                    if (appController.monitoring)
                        appController.stopMonitoring()
                    else
                        appController.startMonitoring()
                }
            }

            Item {
                width: 1
                height: 12
            }
        }
    }
}
