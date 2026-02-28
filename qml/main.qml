import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "components"
import "pages"

Window {
    id: mainWindow
    width: 1200
    height: 800
    visible: true
    title: qsTr("Pulmonary Simulator")

    maximumWidth: 1200
    maximumHeight: 800
    minimumWidth: 1200
    minimumHeight: 800

    property string currentPage: "ATS24Page"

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
                anchors.margins: Theme.defaultMargin
                spacing: Theme.defaultMargin

                // Logo/Title Area
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 120
                    Layout.alignment: Qt.AlignTop | Qt.AlignHCenter

                    Rectangle {
                        anchors.centerIn: parent
                        width: 60; height: 60
                        color: Theme.primaryColor
                        radius: 12
                        Text {
                            anchors.centerIn: parent
                            text: "~"
                            color: "white"
                            font.pixelSize: 32
                            font.bold: true
                        }
                    }
                }

                NavigationButton {
                    iconText: "≋"
                    text: "ATS-24"
                    isActive: currentPage === "ATS24Page"
                    onClicked: {
                        currentPage = "ATS24Page"
                        stackView.replace("qrc:/qml/pages/ATS24Page.qml")
                    }
                }

                NavigationButton {
                    iconText: "≈"
                    text: "ATS-26"
                    isActive: currentPage === "ATS26Page"
                    onClicked: {
                        currentPage = "ATS26Page"
                        stackView.replace("qrc:/qml/pages/ATS26Page.qml")
                    }
                }

                NavigationButton {
                    iconText: "∿"
                    text: "C1-C13"
                    isActive: currentPage === "C1C13Page"
                    onClicked: {
                        currentPage = "C1C13Page"
                        stackView.replace("qrc:/qml/pages/C1C13Page.qml")
                    }
                }

                NavigationButton {
                    iconText: "⎚"
                    text: "CALIB"
                    isActive: currentPage === "CalibrationPage"
                    onClicked: {
                        calibPasswordDialog.open()
                    }
                }

                Item { Layout.fillHeight: true } // Spacer

                NavigationButton {
                    iconText: "⚙"
                    text: "SETTINGS"
                    isActive: currentPage === "CustomizePage"
                    onClicked: {
                        currentPage = "CustomizePage"
                        stackView.replace("qrc:/qml/pages/CustomizePage.qml")
                    }
                }
                
                Item { Layout.preferredHeight: 20 }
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
                            Layout.fillWidth: true
                            Layout.preferredHeight: 58
                            radius: 10
                            color: {
                                if (modelData === "OK") return Theme.primaryColor
                                return Theme.backgroundColor
                            }
                            border.color: {
                                if (modelData === "OK") return Theme.primaryColor
                                return Theme.borderDark
                            }
                            border.width: 1

                            Text {
                                anchors.centerIn: parent
                                text: modelData
                                font.pixelSize: modelData === "OK" || modelData === "DEL" ? 15 : 22
                                font.bold: true
                                color: {
                                    if (modelData === "OK") return "white"
                                    return Theme.textMain
                                }
                            }

                            MouseArea {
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
                    color: Theme.backgroundColor
                    border.color: Theme.borderDark
                    Text {
                        anchors.centerIn: parent
                        text: "取消"
                        color: Theme.textMain
                        font.bold: true
                        font.pixelSize: 14
                    }
                    MouseArea {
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

    // Event listener for global focus
    onActiveFocusItemChanged: {
        if (activeFocusItem && (activeFocusItem instanceof TextField || activeFocusItem instanceof TextInput)) {
            activeInput = activeFocusItem
        }
    }

    // ── Splash Screen ───────────────────────────────────────────────────────
    Rectangle {
        id: splashScreen
        anchors.fill: parent
        color: "#001a33" // 使用深蓝色背景，区别于全黑，方便确认 Splash 是否启动
        z: 1000
        visible: opacity > 0

        Image {
            id: splashImage
            anchors.fill: parent
            // 修正路径：尝试使用单斜杠 file:/ 方案以提升在某些嵌入式环境下的绝对路径兼容性
            source: "file:/root/Pulmonary/bin/splash.png"
            fillMode: Image.PreserveAspectCrop
            asynchronous: false // 关闭异步加载，确保由于文件就在本地能立即显示
            onStatusChanged: {
                if (status === Image.Error) {
                    console.log("Splash Image Load Error: " + source)
                    // 如果加载失败，3秒后依然会淡出
                }
            }
        }

        Behavior on opacity {
            NumberAnimation { duration: 800; easing.type: Easing.InOutQuad }
        }

        Timer {
            id: splashTimer
            interval: 3000
            running: true
            onTriggered: {
                splashScreen.opacity = 0
            }
        }
    }
}
