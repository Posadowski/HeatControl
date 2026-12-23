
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

                text: theme.darkMode ? qsTr("Enable light theme") : qsTr("Enable dark theme")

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
            Text {
                width: Math.min(parent.width * 0.85, 360)
                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("Language")

                color: theme.text
                font.pixelSize: 16
                horizontalAlignment: Text.AlignLeft
            }
            ComboBox {
                id: languageSelector

                width: Math.min(parent.width * 0.85, 360)
                height: 48
                anchors.horizontalCenter: parent.horizontalCenter

                model: translationManager.availableLanguages

                textRole: "name"
                valueRole: "code"

                currentIndex: {
                    const index = indexOfValue(translationManager.selectedLanguage)
                    return index >= 0 ? index : 0
                }

                onActivated: function(index) {
                    const language = valueAt(index)

                    appSettings.language = language
                    translationManager.setLanguage(language)
                }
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

                text: !appController.statusAvailable ? qsTr("Waiting for data…")
                      : appController.statusStale ? qsTr("No recent updates")
                      : qsTr("Connected")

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
                      ? qsTr("Temperature: %1 °C").arg(appController.temperature.toFixed(2))
                      : qsTr("Temperature: invalid reading")

                color: theme.text
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap

                visible: appController.statusAvailable
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("Target temperature: %1 °C")
                      .arg(appController.targetTemperature.toFixed(2))

                color: theme.text
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap

                visible: appController.statusAvailable
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("Heater: %1")
                      .arg(appController.heaterEnabled ? qsTr("On") : qsTr("Off"))

                color: theme.text
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap

                visible: appController.statusAvailable
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("Sensor: %1")
                      .arg(appController.sensorOk ? qsTr("OK") : qsTr("Error"))

                color: theme.text
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap

                visible: appController.statusAvailable
            }


            Column {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 8

                visible: appController.statusAvailable

                Text {
                    text: qsTr("Sensors")
                    color: theme.text
                    font.pixelSize: 20
                    font.bold: true
                }

                Repeater {
                    model: appController.sensors

                    delegate: Rectangle {
                        required property var modelData

                        width: parent.width
                        height: sensorInfo.implicitHeight + 20

                        color: theme.buttonBackground
                        border.color: theme.buttonBorder
                        radius: 8

                        Column {
                            id: sensorInfo

                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 5

                            Text {
                                width: parent.width

                                text: modelData.id
                                      + (modelData.id === appController.primarySensorId
                                         ? " (" + qsTr("Primary") + ")"
                                         : "")

                                color: theme.text
                                font.pixelSize: 16
                                font.bold: true
                                wrapMode: Text.WordWrap
                            }

                            Text {
                                width: parent.width

                                text: modelData.value === undefined
                                      || modelData.value === null
                                      ? qsTr("Invalid reading")
                                      : qsTr("Value: %1 °C").arg(modelData.value.toFixed(2))

                                color: theme.text
                                font.pixelSize: 14
                                wrapMode: Text.WordWrap
                            }

                            Text {
                                width: parent.width

                                text: qsTr("Age: %1 ms").arg(modelData.age_ms)

                                color: theme.text
                                font.pixelSize: 14
                            }
                        }
                    }
                }

                Text {
                    visible: appController.sensors.length === 0

                    text: qsTr("No sensors reported yet")
                    color: theme.text
                    font.pixelSize: 14
                }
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

                text: qsTr("Read status")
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

                text: appController.monitoring
                      ? qsTr("Stop monitoring")
                      : qsTr("Resume monitoring")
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
