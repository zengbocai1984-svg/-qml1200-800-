import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Popup {
    id: keypad

    property string targetLabel: ""
    property string currentValue: ""
    property bool allowSign: true

    signal accepted(real value)
    signal cancelled()

    x: parent ? (parent.width - width) / 2 : 0
    y: parent ? (parent.height - height) / 2 : 0
    width: 340
    height: 520
    modal: true
    focus: true
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside

    background: Rectangle {
        color: Theme.panelColor
        radius: 20
        border.color: Theme.primaryColor
        border.width: 1
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        Text {
            text: keypad.targetLabel
            color: Theme.textMain
            font.bold: true
            font.pixelSize: 20
            Layout.alignment: Qt.AlignHCenter
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 56
            color: Theme.backgroundColor
            radius: 12
            border.color: Theme.borderDark
            border.width: 1

            Text {
                anchors.centerIn: parent
                text: keypad.currentValue === "" ? "0" : keypad.currentValue
                color: Theme.primaryColor
                font.bold: true
                font.pixelSize: 32
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 3
            columnSpacing: 12
            rowSpacing: 12

            Repeater {
                model: keypad.allowSign
                       ? ["1", "2", "3", "4", "5", "6", "7", "8", "9", "SIGN", ".", "0", "Back"]
                       : ["1", "2", "3", "4", "5", "6", "7", "8", "9", ".", "0", "Back"]
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 52
                    color: modelData === "Back" ? "transparent" : Theme.backgroundColor
                    radius: 12
                    border.color: Theme.borderDark
                    border.width: 1

                    Text {
                        anchors.centerIn: parent
                        text: modelData === "Back" ? "删除"
                              : modelData === "SIGN" ? "正负"
                              : modelData
                        color: Theme.textMain
                        font.bold: true
                        font.pixelSize: 20
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            if (modelData === "Back") {
                                if (keypad.currentValue.length > 0)
                                    keypad.currentValue = keypad.currentValue.substring(0, keypad.currentValue.length - 1)
                            } else if (modelData === "SIGN") {
                                if (keypad.currentValue.length === 0 || keypad.currentValue === "0") {
                                    keypad.currentValue = "-"
                                } else if (keypad.currentValue.charAt(0) === "-") {
                                    keypad.currentValue = keypad.currentValue.substring(1)
                                } else {
                                    keypad.currentValue = "-" + keypad.currentValue
                                }
                            } else if (modelData === ".") {
                                if (!keypad.currentValue.includes("."))
                                    keypad.currentValue += "."
                            } else {
                                if (keypad.currentValue === "0") keypad.currentValue = modelData
                                else keypad.currentValue += modelData
                            }
                        }
                        onPressed: parent.opacity = 0.5
                        onReleased: parent.opacity = 1.0
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 16

            Button {
                Layout.fillWidth: true
                Layout.preferredHeight: 50
                text: "取消"
                onClicked: {
                    keypad.cancelled()
                    keypad.close()
                }
                background: Rectangle {
                    color: "transparent"
                    radius: 12
                    border.color: Theme.borderDark
                }
                contentItem: Text {
                    text: "取消"
                    color: Theme.textMain
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Button {
                Layout.fillWidth: true
                Layout.preferredHeight: 50
                text: "确认"
                onClicked: {
                    var parsedValue = parseFloat(keypad.currentValue)
                    if (!isNaN(parsedValue))
                        keypad.accepted(parsedValue)
                    keypad.close()
                }
                background: Rectangle {
                    color: Theme.primaryColor
                    radius: 12
                }
                contentItem: Text {
                    text: "确认"
                    color: "white"
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }
}
