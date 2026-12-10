import QtQuick
import QtQuick.Window
import QtQuick.Controls

Window {
    width: 900
    height: 600

    visible: true
    title: "HeatControl"

    color: "#20242b"

    Column {
        anchors.centerIn: parent
        spacing: 15

        Text {
            text: !appController.statusAvailable ? "Oczekiwanie na dane…"
                  : appController.statusStale    ? "Brak aktualizacji"
                  : "Połączono"

            color: !appController.statusAvailable ? "white"
                   : appController.statusStale    ? "yellow"
                   : "lightgreen" // kolor dla stanu „Połączono”

            font.pixelSize: 24
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
        }

        Text {
            text: appController.temperatureValid
                  ? "Temperatura: " + appController.temperature.toFixed(2) + " °C"
                  : "Temperatura: brak prawidłowego pomiaru"

            color: "white"
            font.pixelSize: 28
            horizontalAlignment: Text.AlignHCenter
            visible: appController.statusAvailable
        }

        Text {
            text: "Zadana Temperatura: " + appController.targetTemperature.toFixed(2) + " °C"
            color: "white"
            font.pixelSize: 28
            horizontalAlignment: Text.AlignHCenter
            visible: appController.statusAvailable
        }

        Text {
            text: "Grzałka jest: " + (appController.heaterEnabled ? "Włączona" : "Wyłączona")
            color: "white"
            font.pixelSize: 28
            horizontalAlignment: Text.AlignHCenter
            visible: appController.statusAvailable
        }

        Text {
            text: "Sensor: " + (appController.sensorOk ? "Sprawny" : "Błąd")
            color: "white"
            font.pixelSize: 28
            horizontalAlignment: Text.AlignHCenter
            visible: appController.statusAvailable
        }
        Text {
            text: appController.errorMessage
            color: "#ff5555"
            font.pixelSize: 16
        }
        Button {
            contentItem: Text {
                text: "Odczytaj status"
                color: "black"
            }
            onClicked: {
                appController.requestStatus()
            }
        }
        Button {
            contentItem: Text {
                text: (appController.monitoring ? "Zatrzymaj" : "Wznów") + " monitorowanie"
                color: "black"
            }
            onClicked: {
                (appController.monitoring ? appController.stopMonitoring() : appController.startMonitoring())
            }
        }
    }
}
