
import QtQuick
import QtQuick.Window
import QtQuick.Controls

Window {
    id: root

    width: 900
    height: 600

    visible: true
    title: "HeatControl"
    color: "#20242b"

    Flickable {
        id: flickable

        anchors.fill: parent

        clip: true
        contentWidth: width
        contentHeight: contentColumn.implicitHeight

        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: contentColumn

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

                color: !appController.statusAvailable ? "white"
                       : appController.statusStale ? "yellow"
                       : "lightgreen"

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

                color: "white"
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

                color: "white"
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

                color: "white"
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

                color: "white"
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap

                visible: appController.statusAvailable
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: appController.errorMessage

                color: "#ff5555"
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

                contentItem: Text {
                    text: requestButton.text
                    font: requestButton.font
                    color: "black"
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

                contentItem: Text {
                    text: monitoringButton.text
                    font: monitoringButton.font
                    color: "black"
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
