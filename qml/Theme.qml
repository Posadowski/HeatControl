import QtQuick

QtObject {
    id: theme

    property bool darkMode: true

    readonly property color background: darkMode ? "#101216" : "#F3F5F8"
    readonly property color surface: darkMode ? "#1B1F26" : "#FFFFFF"
    readonly property color surfaceBorder: darkMode ? "#303640" : "#DCE1E8"

    readonly property color text: darkMode ? "#F5F7FA" : "#202630"
    readonly property color secondaryText: darkMode ? "#AAB2C0" : "#687386"

    readonly property color accent: darkMode ? "#64B5F6" : "#1976D2"
    readonly property color success: darkMode ? "#81C784" : "#218838"
    readonly property color warning: darkMode ? "#FFD54F" : "#B77900"
    readonly property color error: darkMode ? "#FF6B6B" : "#D32F2F"

    readonly property color buttonBackground: darkMode ? "#303640" : "#E1E7EF"
    readonly property color buttonText: darkMode ? "#FFFFFF" : "#202630"
    readonly property color buttonBorder: darkMode ? "#454D59" : "#C8D0DC"
}
