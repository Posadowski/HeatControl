import QtQuick
import QtQuick.Controls

Page {
    id: root

    required property var theme

    signal openSettings()

    background: Rectangle {
        color: root.theme.background
    }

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


            Item {
                width: parent.width
                height: 48

                ToolButton {
                    anchors.right: parent.right
                    anchors.rightMargin: 8
                    anchors.verticalCenter: parent.verticalCenter

                    width: 48
                    height: 48

                    text: "⚙"
                    font.pixelSize: 28

                    Accessible.name: qsTr("Settings")

                    contentItem: Text {
                        text: parent.text
                        font: parent.font
                        color: root.theme.text
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }

                    background: Rectangle {
                        color: parent.hovered
                               ? root.theme.buttonBackground
                               : "transparent"
                        radius: 8
                    }

                    ToolTip.visible: hovered
                    ToolTip.text: qsTr("Settings")

                    onClicked: root.openSettings()
                }
            }


            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: !appController.statusAvailable ? qsTr("Waiting for data…")
                      : appController.statusStale ? qsTr("No recent updates")
                      : qsTr("Connected")

                color: !appController.statusAvailable ? root.theme.text
                       : appController.statusStale ? root.theme.warning
                       : root.theme.success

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

                color: root.theme.text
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

                color: root.theme.text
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

                color: root.theme.text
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

                color: root.theme.text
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
                    color: root.theme.text
                    font.pixelSize: 20
                    font.bold: true
                }

                Repeater {
                    model: appController.sensors

                    delegate: Rectangle {
                        required property var modelData

                        width: parent.width
                        height: sensorInfo.implicitHeight + 20

                        color: root.theme.buttonBackground
                        border.color: root.theme.buttonBorder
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

                                color: root.theme.text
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

                                color: root.theme.text
                                font.pixelSize: 14
                                wrapMode: Text.WordWrap
                            }

                            Text {
                                width: parent.width
                                text: qsTr("Age: %1 ms").arg(modelData.age_ms)
                                color: root.theme.text
                                font.pixelSize: 14
                            }
                        }
                    }
                }

                Text {
                    visible: appController.sensors.length === 0
                    text: qsTr("No sensors reported yet")
                    color: root.theme.text
                    font.pixelSize: 14
                }
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: appController.errorMessage
                color: root.theme.error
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
                    color: root.theme.buttonBackground
                    border.color: root.theme.buttonBorder
                    radius: 8
                }

                contentItem: Text {
                    text: requestButton.text
                    font: requestButton.font
                    color: root.theme.buttonText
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
                    color: root.theme.buttonBackground
                    border.color: root.theme.buttonBorder
                    radius: 8
                }

                contentItem: Text {
                    text: monitoringButton.text
                    font: monitoringButton.font
                    color: root.theme.buttonText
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
