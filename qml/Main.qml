import QtQuick
import QtQuick.Window
import QtQuick.Controls

Window {
    width: 900
    height: 600

    visible: true
    title: "HeatControl"

    color: "#20242b"
    Timer {
        interval: 5000 // time in millis (5 seconds)
        running: true  // run immediately upon startup
        repeat: true
        triggeredOnStart: true
        onTriggered: {
            appController.requestStatus()
        }
    }

    Column {
        anchors.centerIn: parent
        spacing: 15
        Text {

            text: appController.temperatureValid
                  ? "Temperatura: " + appController.temperature.toFixed(2) + " °C"
                  : "Temperatura: brak prawidłowego pomiaru"

            color: "white"
            font.pixelSize: 28

            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            text: "Zadana Temperatura: " + appController.targetTemperature.toFixed(2) + " °C"

            color: "white"
            font.pixelSize: 28

            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            text: "Grzałka jest: " + (appController.heaterEnabled ? "Włączona" : "Wyłączona")

            color: "white"
            font.pixelSize: 28

            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            text: "Sensor: " + (appController.sensorOk ? "Sprawny" : "Błąd")
            color: "white"
            font.pixelSize: 28
            horizontalAlignment: Text.AlignHCenter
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
    }
}
