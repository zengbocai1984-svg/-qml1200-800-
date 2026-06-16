import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "components"
import "pages"

Window {
    id: mainWindow
    width: 1280
    height: 800
    visible: true
    title: qsTr("Pulmonary Simulator")

    maximumWidth: 1280
    maximumHeight: 800
    minimumWidth: 1280
    minimumHeight: 800

    property string currentPage: "ATS24Page"

    Connections {
        target: appCore
        function onActuatorRunBlocked(message) {
            actuatorRunBlockedDialog.message = message
            actuatorRunBlockedDialog.visible = true
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Sidebar
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: Theme.sidebarWidth
            color: Theme.sidebarColor

            ColumnLayout {
                anchors.fill: parent
                // Remove horizontal margins so buttons fill the sidebar width
                anchors.leftMargin: 0; anchors.rightMargin: 0
                anchors.topMargin: Theme.defaultMargin; anchors.bottomMargin: Theme.defaultMargin
                spacing: 8

                // Logo/Title Area
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 80
                    Layout.alignment: Qt.AlignTop | Qt.AlignHCenter

                    Image {
                        anchors.centerIn: parent
                        width: 78; height: 78
                        source: Theme.isDarkMode ? "qrc:/device_logo_dark.png" : "qrc:/device_logo_light.png"
                        fillMode: Image.PreserveAspectFit
                        smooth: true
                    }
                }

                NavigationButton {
                    iconSourceLight: "qrc:/device_nav_ats24_light.png"
                    iconSourceDark: "qrc:/device_nav_ats24_dark.png"
                    iconSourceActive: "qrc:/device_nav_ats24_active.png"
                    text: "ATS-24"
                    isActive: currentPage === "ATS24Page"
                    onClicked: {
                        currentPage = "ATS24Page"
                        stackView.replace("qrc:/qml/pages/ATS24Page.qml")
                    }
                }

                NavigationButton {
                    iconSourceLight: "qrc:/device_nav_ats26_light.png"
                    iconSourceDark: "qrc:/device_nav_ats26_dark.png"
                    iconSourceActive: "qrc:/device_nav_ats26_active.png"
                    text: "ATS-26"
                    isActive: currentPage === "ATS26Page"
                    onClicked: {
                        currentPage = "ATS26Page"
                        stackView.replace("qrc:/qml/pages/ATS26Page.qml")
                    }
                }

                NavigationButton {
                    iconSourceLight: "qrc:/device_nav_c1_c13_light.png"
                    iconSourceDark: "qrc:/device_nav_c1_c13_dark.png"
                    iconSourceActive: "qrc:/device_nav_c1_c13_active.png"
                    text: "C1-C13"
                    isActive: currentPage === "C1C13Page"
                    onClicked: {
                        currentPage = "C1C13Page"
                        stackView.replace("qrc:/qml/pages/C1C13Page.qml")
                    }
                }

                NavigationButton {
                    iconSourceLight: "qrc:/device_nav_c1_c13_light.png"
                    iconSourceDark: "qrc:/device_nav_c1_c13_dark.png"
                    iconSourceActive: "qrc:/device_nav_c1_c13_active.png"
                    text: "MVV"
                    isActive: currentPage === "MVVPage"
                    onClicked: {
                        currentPage = "MVVPage"
                        stackView.replace("qrc:/qml/pages/MVVPage.qml")
                    }
                }

                NavigationButton {
                    iconSourceLight: "qrc:/device_nav_ats24_light.png"
                    iconSourceDark: "qrc:/device_nav_ats24_dark.png"
                    iconSourceActive: "qrc:/device_nav_ats24_active.png"
                    text: "VC"
                    isActive: currentPage === "VCPage"
                    onClicked: {
                        currentPage = "VCPage"
                        stackView.replace("qrc:/qml/pages/VCPage.qml")
                    }
                }

                NavigationButton {
                    iconSourceLight: "qrc:/device_nav_calib_light.png"
                    iconSourceDark: "qrc:/device_nav_calib_dark.png"
                    iconSourceActive: "qrc:/device_nav_calib_active.png"
                    text: "CALIB"
                    isActive: currentPage === "CalibrationPage"
                    onClicked: {
                        calibPasswordDialog.open()
                    }
                }

                Item { Layout.fillHeight: true } // Spacer

                NavigationButton {
                    iconSourceLight: "qrc:/device_nav_settings_light.png"
                    iconSourceDark: "qrc:/device_nav_settings_dark.png"
                    iconSourceActive: "qrc:/device_nav_settings_active.png"
                    text: "SETTINGS"
                    isActive: currentPage === "CustomizePage"
                    onClicked: {
                        currentPage = "CustomizePage"
                        stackView.replace("qrc:/qml/pages/CustomizePage.qml")
                    }
                }
                
                Item { Layout.preferredHeight: 8 }
            }
        }

        // Main Content Area
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.backgroundColor

            StackView {
                id: stackView
                anchors.fill: parent
                initialItem: "qrc:/qml/pages/ATS24Page.qml"

                // Add fade transitions
                replaceEnter: Transition {
                    PropertyAnimation {
                        property: "opacity"
                        from: 0
                        to: 1
                        duration: 200
                    }
                }
                replaceExit: Transition {
                    PropertyAnimation {
                        property: "opacity"
                        from: 1
                        to: 0
                        duration: 200
                    }
                }
            }
        }
    }

    // ── Run Guard Dialog ───────────────────────────────────────────────────
    Rectangle {
        id: actuatorRunBlockedDialog
        anchors.fill: parent
        color: "#99000000"
        visible: false
        z: 1200

        property string message: "请先点击“伸出推杆”，确认推杆伸出到位后再点击运行。"
        property string title: "运行已取消"

        MouseArea { anchors.fill: parent; onClicked: {} }

        Rectangle {
            anchors.centerIn: parent
            width: 520
            height: 250
            radius: 18
            color: Theme.panelColor
            border.color: Theme.borderDark
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 28
                spacing: 18

                Text {
                    text: actuatorRunBlockedDialog.title
                    color: "#FF9F43"
                    font.pixelSize: 24
                    font.bold: true
                    Layout.alignment: Qt.AlignHCenter
                }

                Text {
                    text: actuatorRunBlockedDialog.message
                    color: Theme.textMain
                    font.pixelSize: 18
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 180
                    Layout.preferredHeight: 56
                    radius: 28
                    color: okRunGuardMouse.pressed ? Qt.darker(Theme.primaryColor, 1.15) : Theme.primaryColor

                    Text {
                        anchors.centerIn: parent
                        text: "知道了"
                        color: "white"
                        font.pixelSize: 18
                        font.bold: true
                    }

                    MouseArea {
                        id: okRunGuardMouse
                        anchors.fill: parent
                        onClicked: actuatorRunBlockedDialog.visible = false
                    }
                }
            }
        }
    }

    // ── Password Dialog Overlay ─────────────────────────────────────────────
    Rectangle {
        id: calibPasswordDialog
        anchors.fill: parent
        color: "#AA000000"
        visible: false
        z: 999

        property string inputPin: ""

        function open() {
            inputPin = ""
            errorText.visible = false
            visible = true
        }

        // Catch mouse clicks to prevent interacting with background
        MouseArea { anchors.fill: parent; onClicked: {} }

        Rectangle {
            anchors.centerIn: parent
            width: 380; height: 500; radius: 16
            color: Theme.panelColor
            border.color: Theme.borderDark
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 24
                spacing: 16

                // Title
                Text {
                    text: "安全验证"
                    color: Theme.primaryColor
                    font.bold: true
                    font.pixelSize: 20
                    Layout.alignment: Qt.AlignHCenter
                }

                Text {
                    text: "请输入 6 位管理密码"
                    color: Theme.textMuted
                    font.pixelSize: 13
                    Layout.alignment: Qt.AlignHCenter
                }

                // PIN display dots
                Row {
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 14

                    Repeater {
                        model: 6
                        Rectangle {
                            width: 18; height: 18; radius: 9
                            color: index < calibPasswordDialog.inputPin.length
                                   ? Theme.primaryColor : "transparent"
                            border.color: Theme.primaryColor
                            border.width: 2
                        }
                    }
                }

                // Error text
                Text {
                    id: errorText
                    text: "密码错误，请重试"
                    color: "#FF4D4D"
                    font.pixelSize: 13
                    visible: false
                    Layout.alignment: Qt.AlignHCenter
                }

                // ── Numpad ────────────────────────────────────────────────
                GridLayout {
                    Layout.fillWidth: true
                    columns: 3
                    rowSpacing: 10
                    columnSpacing: 10

                    // Keys: 1-9, then DEL / 0 / OK
                    Repeater {
                        model: ["1","2","3","4","5","6","7","8","9","DEL","0","OK"]

                        Rectangle {
                            id: keyRect
                            Layout.fillWidth: true
                            Layout.preferredHeight: 58
                            radius: 10
                            
                            // More noticeable scale for embedded board
                            scale: gridMouseArea.pressed ? 0.92 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }

                            color: {
                                if (gridMouseArea.pressed) return Theme.primaryColor
                                if (modelData === "OK") return Theme.primaryColor
                                return Theme.backgroundColor
                            }
                            border.color: {
                                if (gridMouseArea.pressed || modelData === "OK") return Theme.primaryColor
                                return Theme.borderDark
                            }
                            border.width: 1

                            Text {
                                anchors.centerIn: parent
                                text: modelData
                                font.pixelSize: modelData === "OK" || modelData === "DEL" ? 15 : 22
                                font.bold: true
                                color: (gridMouseArea.pressed || modelData === "OK") ? "white" : Theme.textMain
                            }

                            MouseArea {
                                id: gridMouseArea
                                anchors.fill: parent
                                onClicked: {
                                    errorText.visible = false
                                    if (modelData === "DEL") {
                                        // Backspace
                                        if (calibPasswordDialog.inputPin.length > 0)
                                            calibPasswordDialog.inputPin =
                                                calibPasswordDialog.inputPin.slice(0, -1)
                                    } else if (modelData === "OK") {
                                        // Confirm
                                        if (calibPasswordDialog.inputPin === "123456") {
                                            calibPasswordDialog.visible = false
                                            currentPage = "CalibrationPage"
                                            stackView.replace("qrc:/qml/pages/CalibrationPage.qml")
                                        } else {
                                            errorText.visible = true
                                            calibPasswordDialog.inputPin = ""
                                        }
                                    } else {
                                        // Digit
                                        if (calibPasswordDialog.inputPin.length < 6)
                                            calibPasswordDialog.inputPin += modelData
                                        // Auto-confirm when 6 digits entered
                                        if (calibPasswordDialog.inputPin.length === 6) {
                                            if (calibPasswordDialog.inputPin === "123456") {
                                                calibPasswordDialog.visible = false
                                                currentPage = "CalibrationPage"
                                                stackView.replace("qrc:/qml/pages/CalibrationPage.qml")
                                            } else {
                                                errorText.visible = true
                                                calibPasswordDialog.inputPin = ""
                                            }
                                        }
                                    }
                            }
                        }
                    }
                }
            }

                // Cancel button
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 44
                    radius: 8
                    
                    scale: cancelMouseArea.pressed ? 0.92 : 1.0
                    Behavior on scale { NumberAnimation { duration: 150 } }
                    
                    color: cancelMouseArea.pressed ? Theme.primaryColor : Theme.backgroundColor
                    border.color: cancelMouseArea.pressed ? Theme.primaryColor : Theme.borderDark
                    Text {
                        anchors.centerIn: parent
                        text: "取消"
                        color: cancelMouseArea.pressed ? "white" : Theme.textMain
                        font.bold: true
                        font.pixelSize: 14
                    }
                    MouseArea {
                        id: cancelMouseArea
                        anchors.fill: parent
                        onClicked: {
                            calibPasswordDialog.inputPin = ""
                            calibPasswordDialog.visible = false
                        }
                    }
                }
            }
        }
    }
    // ── Global Keyboard Overlay ─────────────────────────────────────────────
    property Item activeInput: null

    FullKeyboard {
        id: globalKeyboard
        z: 2000
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: visible ? 20 : -height - 20
        visible: activeInput !== null
        
        Behavior on anchors.bottomMargin {
            NumberAnimation { duration: 250; easing.type: Easing.OutCubic }
        }

        onKeyClicked: {
            if (activeInput) {
                var pos = activeInput.cursorPosition
                activeInput.text = activeInput.text.slice(0, pos) + key + activeInput.text.slice(pos)
                activeInput.cursorPosition = pos + key.length
            }
        }
        onBackspaceClicked: {
            if (activeInput && activeInput.cursorPosition > 0) {
                var pos = activeInput.cursorPosition
                activeInput.text = activeInput.text.slice(0, pos - 1) + activeInput.text.slice(pos)
                activeInput.cursorPosition = pos - 1
            }
        }
        onDoneClicked: {
            activeInput = null
        }
        onHideClicked: {
            activeInput = null
        }
    }



}
