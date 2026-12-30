
import QtQuick
import QtQuick.Controls

Page {
    id: root

    required property var theme

    signal backRequested()

    background: Rectangle {
        color: root.theme.background
    }

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: settingsColumn.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: settingsColumn

            width: Math.min(parent.width, 650)
            x: (parent.width - width) / 2
            spacing: 16

            Item {
                width: 1
                height: 12
            }

            Button {
                width: Math.min(parent.width * 0.85, 360)
                height: 48
                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("Back")

                background: Rectangle {
                    color: root.theme.buttonBackground
                    border.color: root.theme.buttonBorder
                    radius: 8
                }

                contentItem: Text {
                    text: qsTr("Back")
                    font: parent.font
                    color: root.theme.buttonText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }

                onClicked: root.backRequested()
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("Settings")
                color: root.theme.text
                font.pixelSize: 26
                font.bold: true
            }

            Rectangle {
                width: parent.width * 0.85
                height: 1
                anchors.horizontalCenter: parent.horizontalCenter
                color: root.theme.surfaceBorder
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("Appearance")
                color: root.theme.text
                font.pixelSize: 18
                font.bold: true
            }


            Rectangle {
                width: parent.width * 0.85
                height: 60
                anchors.horizontalCenter: parent.horizontalCenter

                color: root.theme.surface
                border.color: root.theme.surfaceBorder
                radius: 8

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 12
                    anchors.verticalCenter: parent.verticalCenter

                    text: qsTr("Dark theme")
                    color: root.theme.text
                    font.pixelSize: 16
                }

                Switch {
                    anchors.right: parent.right
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter

                    checked: appSettings.darkMode

                    onToggled: appSettings.darkMode = checked
                }
            }


            Rectangle {
                width: parent.width * 0.85
                height: 1
                anchors.horizontalCenter: parent.horizontalCenter
                color: root.theme.surfaceBorder
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("Language")
                color: root.theme.text
                font.pixelSize: 18
                font.bold: true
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

                background: Rectangle {
                    color: root.theme.buttonBackground
                    border.color: root.theme.buttonBorder
                    radius: 8
                }

                contentItem: Text {
                    leftPadding: 12
                    rightPadding: languageSelector.indicator.width + 8

                    text: languageSelector.displayText
                    font: languageSelector.font
                    color: root.theme.text

                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                indicator: Item {
                    width: 18
                    height: 18

                    x: languageSelector.width - width - 12
                    y: (languageSelector.height - height) / 2

                    rotation: languageSelector.popup.visible ? 180 : 0

                    Rectangle {
                        width: 8
                        height: 2
                        radius: 1

                        x: 2
                        y: 7

                        rotation: 45

                        color: root.theme.text
                    }

                    Rectangle {
                        width: 8
                        height: 2
                        radius: 1

                        x: 8
                        y: 7

                        rotation: -45

                        color: root.theme.text
                    }

                    Behavior on rotation {
                        NumberAnimation {
                            duration: 150
                        }
                    }
                }

                delegate: ItemDelegate {
                    width: languageSelector.width
                    height: 44

                    highlighted: languageSelector.highlightedIndex === index

                    background: Rectangle {
                        color: highlighted
                               ? root.theme.buttonBorder
                               : root.theme.surface
                    }

                    contentItem: Text {
                        text: languageSelector.textAt(index)
                        color: root.theme.text
                        font: languageSelector.font
                        verticalAlignment: Text.AlignVCenter
                        leftPadding: 12
                    }
                }

                popup: Popup {
                    y: languageSelector.height
                    width: languageSelector.width
                    implicitHeight: contentItem.implicitHeight
                    padding: 1

                    contentItem: ListView {
                        clip: true
                        implicitHeight: contentHeight
                        model: languageSelector.popup.visible
                               ? languageSelector.delegateModel
                               : null

                        currentIndex: languageSelector.highlightedIndex
                        ScrollIndicator.vertical: ScrollIndicator {}
                    }

                    background: Rectangle {
                        color: root.theme.surface
                        border.color: root.theme.buttonBorder
                        radius: 8
                    }
                }

                onActivated: function(index) {
                    const language = valueAt(index)

                    appSettings.language = language
                    translationManager.setLanguage(language)
                }
            }


            Rectangle {
                width: parent.width * 0.85
                height: 1
                anchors.horizontalCenter: parent.horizontalCenter
                color: root.theme.surfaceBorder
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("Updates")
                color: root.theme.text
                font.pixelSize: 18
                font.bold: true
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                text: qsTr("Installed version: %1")
                      .arg(updateManager.currentVersion)

                color: root.theme.text
                font.pixelSize: 14
            }

            Button {
                width: Math.min(parent.width * 0.85, 360)
                height: 48
                anchors.horizontalCenter: parent.horizontalCenter

                enabled: !updateManager.checking
                         && !updateManager.downloading

                text: updateManager.checking
                      ? qsTr("Checking...")
                      : qsTr("Check for updates")

                onClicked: updateManager.checkForUpdates()

                background: Rectangle {
                    color: root.theme.buttonBackground
                    border.color: root.theme.buttonBorder
                    radius: 8
                }

                contentItem: Text {
                    text: parent.text
                    font: parent.font
                    color: root.theme.buttonText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                visible: updateManager.latestVersion !== ""

                text: qsTr("Latest version: %1")
                      .arg(updateManager.latestVersion)

                color: root.theme.text
                font.pixelSize: 14
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                visible: updateManager.updateAvailable

                text: qsTr("A new version is available.")
                color: root.theme.text
                font.pixelSize: 14
                font.bold: true
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                visible: updateManager.latestVersion !== ""
                         && !updateManager.updateAvailable
                         && updateManager.errorMessage === ""

                text: qsTr("You are using the latest version.")
                color: root.theme.text
                font.pixelSize: 14
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                visible: updateManager.releaseNotes !== ""

                text: updateManager.releaseNotes
                color: root.theme.text
                font.pixelSize: 14
                wrapMode: Text.Wrap
            }

            Button {
                width: Math.min(parent.width * 0.85, 360)
                height: 48
                anchors.horizontalCenter: parent.horizontalCenter

                visible: updateManager.updateAvailable
                         && updateManager.downloadedFilePath === ""

                enabled: updateManager.platformAssetIndex >= 0
                         && !updateManager.downloading

                text: qsTr("Download update")

                onClicked: {
                    updateManager.downloadAsset(
                        updateManager.platformAssetIndex
                    )
                }

                background: Rectangle {
                    color: root.theme.buttonBackground
                    border.color: root.theme.buttonBorder
                    radius: 8
                }

                contentItem: Text {
                    text: parent.text
                    font: parent.font
                    color: root.theme.buttonText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Button {
                width: Math.min(parent.width * 0.85, 360)
                height: 48
                anchors.horizontalCenter: parent.horizontalCenter

                visible: updateManager.downloadedFilePath !== ""
                enabled: !updateManager.downloading

                text: qsTr("Install update")

                onClicked: updateManager.installUpdate()

                background: Rectangle {
                    color: root.theme.buttonBackground
                    border.color: root.theme.buttonBorder
                    radius: 8
                }

                contentItem: Text {
                    text: parent.text
                    font: parent.font
                    color: root.theme.buttonText
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                visible: updateManager.updateAvailable
                         && updateManager.platformAssetIndex < 0

                text: qsTr("No update package is available for this platform.")
                color: root.theme.text
                font.pixelSize: 14
                wrapMode: Text.Wrap
            }

            ProgressBar {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                visible: updateManager.downloading
                from: 0
                to: 100
                value: updateManager.downloadProgress
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                visible: updateManager.downloading

                text: qsTr("Downloading: %1%")
                      .arg(updateManager.downloadProgress)

                color: root.theme.text
                font.pixelSize: 14
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                visible: updateManager.downloadedFilePath !== ""

                text: qsTr("Update downloaded successfully.")
                color: root.theme.text
                font.pixelSize: 14
                wrapMode: Text.Wrap
            }

            Text {
                width: parent.width * 0.85
                anchors.horizontalCenter: parent.horizontalCenter

                visible: updateManager.errorMessage !== ""

                text: updateManager.errorMessage
                color: root.theme.text
                font.pixelSize: 14
                wrapMode: Text.Wrap
            }

            Item {
                width: 1
                height: 12
            }
        }
    }
}
