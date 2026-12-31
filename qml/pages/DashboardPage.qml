import QtQuick
import QtQuick.Controls

Page {
    id: root

    required property var theme

    signal openSettings()

    property string targetTemperatureText:
        Number(appController.targetTemperature).toFixed(2)

    readonly property string connectionStatus:
        !appController.statusAvailable ? qsTr("Waiting for data...")
        : appController.statusStale ? qsTr("No recent updates")
        : qsTr("Connected")

    readonly property string temperatureDisplay:
        appController.temperatureValid
        ? qsTr("Temperature: %1 °C").arg(appController.temperature.toFixed(2))
        : qsTr("Temperature: invalid reading")

    readonly property string targetTemperatureDisplay:
        qsTr("Target temperature: %1 °C")
        .arg(appController.targetTemperature.toFixed(2))

    readonly property string heaterStatusDisplay:
        qsTr("Heater: %1").arg(
            appController.heaterEnabled ? qsTr("On") : qsTr("Off")
        )

    function parseTargetTemperature(value) {
        return Number(String(value).replace(",", "."))
    }

    function isTargetTemperatureValid(value) {
        const text = String(value).trim()

        if (text.length === 0)
            return false

        const temperature = parseTargetTemperature(text)

        return Number.isFinite(temperature)
                && temperature >= -20
                && temperature <= 105
    }

    Connections {
        target: appController

        function onTargetTemperatureChanged() {
            root.targetTemperatureText =
                Number(appController.targetTemperature).toFixed(2)
        }
    }

    background: Rectangle {
        color: root.theme.background
    }

    Flickable {
        id: flickable
        objectName: "dashboardFlickable"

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
                    objectName: "settingsButton"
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
                objectName: "connectionStatusText"
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: root.connectionStatus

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

                text: root.temperatureDisplay

                color: root.theme.text
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                visible: appController.statusAvailable
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: root.targetTemperatureDisplay

                color: root.theme.text
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                visible: appController.statusAvailable
            }

            Text {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                text: root.heaterStatusDisplay

                color: root.theme.text
                font.pixelSize: Math.max(18, Math.min(28, root.width * 0.055))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                visible: appController.statusAvailable
            }

            Column {
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter
                spacing: 12

                visible: appController.statusAvailable

                Text {
                    text: qsTr("Heater control")
                    color: root.theme.text
                    font.pixelSize: 20
                    font.bold: true
                }

                Rectangle {
                    objectName: "heaterControlRectangle"
                    width: parent.width
                    height: controlColumn.implicitHeight + 24

                    color: root.theme.surface
                    border.color: root.theme.surfaceBorder
                    radius: 12

                    Column {
                        id: controlColumn
                        objectName: "controlColumn"

                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 12

                        Text {
                            text: qsTr("Set target temperature")
                            color: root.theme.text
                            font.pixelSize: 16
                            font.bold: true
                        }

                        Row {
                            width: parent.width
                            spacing: 8

                            Button {
                                objectName: "decreaseTemperatureButton"
                                width: 48
                                height: 48
                                text: "−"
                                enabled: appController.sensorOk
                                         && appController.statusAvailable
                                         && !appController.statusStale
                                         && !appController.commandPending
                                         && root.isTargetTemperatureValid(root.targetTemperatureText)
                                         && root.parseTargetTemperature(root.targetTemperatureText) > -20

                                onClicked: {
                                    if (!enabled)
                                        return
                                    root.targetTemperatureText =
                                            (Math.ceil(root.parseTargetTemperature(root.targetTemperatureText) * 2 - 1) / 2)
                                            .toFixed(2)
                                }
                            }

                            TextField {
                                id: targetTemperatureInput
                                objectName: "targetTemperatureInput"

                                width: parent.width - 112
                                height: 48

                                text: root.targetTemperatureText

                                horizontalAlignment: TextInput.AlignHCenter
                                verticalAlignment: TextInput.AlignVCenter

                                color: root.theme.text
                                font.pixelSize: 20
                                selectByMouse: true

                                enabled: appController.sensorOk
                                         && appController.statusAvailable
                                         && !appController.statusStale
                                         && !appController.commandPending

                                inputMethodHints: Qt.ImhFormattedNumbersOnly

                                validator: RegularExpressionValidator {
                                    regularExpression: /^(?:-(?:(?:0|[1-9]|1[0-9])(?:[.,][0-9]{0,2})?|20(?:[.,]0{0,2})?)|(?:(?:0|[1-9][0-9]?)(?:[.,][0-9]{0,2})?|100(?:[.,][0-9]{0,2})?|10[1-4](?:[.,][0-9]{0,2})?|105(?:[.,]0{0,2})?))$/
                                }

                                background: Rectangle {
                                    color: root.theme.background
                                    border.color: targetTemperatureInput.activeFocus
                                                   ? root.theme.accent
                                                   : root.theme.surfaceBorder
                                    radius: 8
                                }

                                onTextEdited: {
                                    root.targetTemperatureText = text
                                }
                            }

                            Button {
                                objectName: "increaseTemperatureButton"
                                width: 48
                                height: 48
                                text: "+"

                                enabled: appController.sensorOk
                                         && appController.statusAvailable
                                         && !appController.statusStale
                                         && !appController.commandPending
                                         && root.isTargetTemperatureValid(root.targetTemperatureText)
                                         && root.parseTargetTemperature(root.targetTemperatureText) < 105

                                onClicked: {
                                    if (!enabled)
                                        return
                                    root.targetTemperatureText =
                                            (Math.floor(root.parseTargetTemperature(root.targetTemperatureText) * 2 + 1) / 2)
                                            .toFixed(2)
                                }
                            }
                        }

                        Button {
                            objectName: "applyTemperatureButton"
                            width: parent.width
                            height: 48

                            text: appController.commandPending
                                  ? qsTr("Please wait...")
                                  : qsTr("Apply temperature")

                            enabled: appController.sensorOk
                                     && appController.statusAvailable
                                     && !appController.statusStale
                                     && !appController.commandPending
                                     && root.targetTemperatureText.trim().length > 0
                                     && isFinite(root.parseTargetTemperature(root.targetTemperatureText))
                                     && root.parseTargetTemperature(root.targetTemperatureText) >= -20
                                     && root.parseTargetTemperature(root.targetTemperatureText) <= 105
                                     && root.parseTargetTemperature(root.targetTemperatureText)
                                        !== appController.targetTemperature

                            onClicked: {
                                if (!enabled)
                                    return

                                appController.setTargetTemperature(
                                    root.parseTargetTemperature(root.targetTemperatureText)
                                )
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: root.theme.surfaceBorder
                        }

                        Text {
                            text: qsTr("Heater")
                            color: root.theme.text
                            font.pixelSize: 16
                            font.bold: true
                        }

                        Button {
                            objectName: "heaterButton"
                            width: parent.width
                            height: 48
                            text: appController.heaterEnabled
                                  ? qsTr("Stop heater")
                                  : qsTr("Start heater")

                            enabled: !appController.commandPending
                                     && (appController.heaterEnabled
                                         || (appController.statusAvailable
                                             && !appController.statusStale
                                             && appController.sensorOk
                                             && appController.temperatureValid))

                            onClicked: {
                                if (!enabled)
                                        return
                                if (appController.heaterEnabled)
                                    appController.stopHeater()
                                else
                                    appController.startHeater()
                            }
                        }

                        Text {
                            width: parent.width
                            visible: appController.statusAvailable
                                     && !appController.sensorOk

                            text: qsTr("Heater control is unavailable because the sensor is not working.")

                            color: root.theme.error
                            font.pixelSize: 14
                            wrapMode: Text.WordWrap
                            horizontalAlignment: Text.AlignHCenter
                        }

                        Text {
                            width: parent.width
                            visible: appController.commandPending

                            text: qsTr("Waiting for device confirmation...")

                            color: root.theme.secondaryText
                            font.pixelSize: 14
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                        }

                        Text {
                            objectName: "commandErrorText"
                            width: parent.width
                            visible: appController.commandError.length > 0

                            text: appController.commandError

                            color: root.theme.error
                            font.pixelSize: 14
                            wrapMode: Text.WordWrap
                        }
                    }
                }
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
                objectName: "communicationErrorText"
                width: parent.width * 0.92
                anchors.horizontalCenter: parent.horizontalCenter

                visible: appController.errorMessage.length > 0

                text: appController.errorMessage
                color: root.theme.error
                font.pixelSize: 16
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
            }

            Button {
                id: requestButton
                objectName: "requestButton"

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
                objectName: "monitoringButton"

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
