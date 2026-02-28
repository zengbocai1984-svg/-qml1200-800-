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
        color: "#AA000000" // Modal overlay color
        visible: false
        z: 999 // Ensure it's on top of everything

        function open() {
            passwordField.text = ""
            errorText.visible = false
            visible = true
            passwordField.forceActiveFocus()
        }

        // Catch mouse clicks to prevent interacting with background
        MouseArea { anchors.fill: parent; onClicked: {} }

        Rectangle {
            anchors.centerIn: parent
            width: 360; height: 260; radius: 16
            color: Theme.panelColor
            border.color: Theme.borderDark
            border.width: 1

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 30
                spacing: 20

                Text {
                    text: "安全验证"
                    color: Theme.primaryColor
                    font.bold: true
                    font.pixelSize: 20
                    Layout.alignment: Qt.AlignHCenter
                }

                Text {
                    text: "正在进入校准界面，请输入管理密码"
                    color: Theme.textMuted
                    font.pixelSize: 14
                    Layout.alignment: Qt.AlignHCenter
                }

                // Password Input Field
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 50
                    radius: 8
                    color: Theme.backgroundColor
                    border.color: errorText.visible ? "#FF4D4D" : Theme.borderDark
                    border.width: 1

                    TextField {
                        id: passwordField
                        anchors.fill: parent
                        leftPadding: 16
                        rightPadding: 16
                        color: Theme.textMain
                        font.pixelSize: 16
                        echoMode: TextInput.Password
                        placeholderText: "请输入 6 位管理密码"
                        placeholderTextColor: Theme.textMuted
                        background: Item {} // Remove default styling
                        onAccepted: loginBtn.checkPassword()
                    }
                }

                Text {
                    id: errorText
                    text: "密码错误，请确认后再试"
                    color: "#FF4D4D"
                    font.pixelSize: 12
                    visible: false
                    Layout.alignment: Qt.AlignHCenter
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 16

                    // Cancel Button
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 46
                        radius: 8
                        color: Theme.backgroundColor
                        border.color: Theme.borderDark
                        Text {
                            anchors.centerIn: parent
                            text: "取消"
                            color: Theme.textMain
                            font.bold: true
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: calibPasswordDialog.visible = false
                        }
                    }

                    // Confirm Button
                    Rectangle {
                        id: loginBtn
                        Layout.fillWidth: true
                        Layout.preferredHeight: 46
                        radius: 8
                        color: Theme.primaryColor

                        function checkPassword() {
                            if (passwordField.text === "123456") { // 默认密码
                                calibPasswordDialog.visible = false
                                currentPage = "CalibrationPage"
                                stackView.replace("qrc:/qml/pages/CalibrationPage.qml")
                            } else {
                                errorText.visible = true
                            }
                        }

                        Text {
                            anchors.centerIn: parent
                            text: "验证"
                            color: "white"
                            font.bold: true
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: loginBtn.checkPassword()
                        }
                    }
                }
            }
        }
    }
}
