import QtQuick 2.15
import QtQuick.Layouts 1.15
import QtQuick.Controls 2.15
import ".."

Rectangle {
    id: root
    width: 900
    height: 320
    color: "#2C3442"
    radius: 12
    border.color: "#3D4859"
    border.width: 1

    signal keyClicked(string key)
    signal backspaceClicked()
    signal doneClicked()
    signal hideClicked()

    property bool isShifted: false
    property bool isSymbols: false
    property bool numericOnly: false

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        GridLayout {
            visible: root.numericOnly
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: 3
            rowSpacing: 10
            columnSpacing: 10

            Repeater {
                model: ["1", "2", "3",
                        "4", "5", "6",
                        "7", "8", "9",
                        ".", "0", "Back",
                        "DONE", "HIDE"]
                delegate: KeyButton {
                    text: modelData === "Back" ? "删除"
                          : modelData === "DONE" ? "完成"
                          : modelData === "HIDE" ? "收起"
                          : modelData
                    Layout.fillWidth: true
                    Layout.preferredHeight: modelData === "DONE" || modelData === "HIDE" ? 48 : 54
                    color: modelData === "DONE" ? Theme.primaryColor : "#3D4859"
                    onClicked: {
                        if (modelData === "Back") {
                            root.backspaceClicked()
                        } else if (modelData === "DONE") {
                            root.doneClicked()
                        } else if (modelData === "HIDE") {
                            root.hideClicked()
                        } else {
                            root.keyClicked(modelData)
                        }
                    }
                }
            }
        }

        // Row 1: Numbers
        RowLayout {
            visible: !root.numericOnly
            spacing: 8
            Layout.fillWidth: true
            Repeater {
                model: isSymbols ? ["[", "]", "{", "}", "#", "%", "^", "*", "+", "="] : ["1", "2", "3", "4", "5", "6", "7", "8", "9", "0"]
                delegate: KeyButton {
                    text: modelData
                    Layout.fillWidth: true
                    onClicked: root.keyClicked(text)
                }
            }
        }

        // Row 2: QWERTY 1
        RowLayout {
            visible: !root.numericOnly
            spacing: 8
            Layout.fillWidth: true
            Repeater {
                model: isSymbols ? ["_", "\\", "|", "~", "<", ">", "`", "+", "*", "#"] : ["q", "w", "e", "r", "t", "y", "u", "i", "o", "p"]
                delegate: KeyButton {
                    text: root.isShifted ? (isSymbols ? modelData : modelData.toUpperCase()) : modelData
                    Layout.fillWidth: true
                    onClicked: root.keyClicked(text)
                }
            }
        }

        // Row 3: ASDF... (9 keys)
        RowLayout {
            visible: !root.numericOnly
            spacing: 8
            Layout.fillWidth: true
            Item { Layout.preferredWidth: 20 } // Padding to stagger row
            Repeater {
                model: isSymbols ? [".", ",", "?", "!", "'", "\"", ":", ";", "(", ")"] : ["a", "s", "d", "f", "g", "h", "j", "k", "l"]
                delegate: KeyButton {
                    text: root.isShifted ? (isSymbols ? modelData : modelData.toUpperCase()) : modelData
                    Layout.fillWidth: true
                    onClicked: root.keyClicked(text)
                }
            }
            Item { Layout.preferredWidth: 20 }
        }

        // Row 4: Shift + ZXCVBNM + Backspace (7 letters)
        RowLayout {
            visible: !root.numericOnly
            spacing: 8
            Layout.fillWidth: true
            
            KeyButton {
                Layout.preferredWidth: 120
                Layout.fillWidth: false
                text: "大写"
                color: root.isShifted ? Theme.primaryColor : "#3D4859"
                onClicked: root.isShifted = !root.isShifted
            }

            Repeater {
                model: isSymbols ? ["-", "/", ":", ";", "(", ")", "$", "&", "@", "\""] : ["z", "x", "c", "v", "b", "n", "m"]
                delegate: KeyButton {
                    text: root.isShifted ? (isSymbols ? modelData : modelData.toUpperCase()) : modelData
                    Layout.fillWidth: true
                    onClicked: root.keyClicked(text)
                }
            }

            KeyButton {
                Layout.preferredWidth: 120
                Layout.fillWidth: false
                text: "删除"
                onClicked: root.backspaceClicked()
            }
        }

        // Row 5: Symbols + Space + Done + Hide
        RowLayout {
            visible: !root.numericOnly
            spacing: 8
            Layout.fillWidth: true

            KeyButton {
                Layout.preferredWidth: 110
                Layout.fillWidth: false
                text: isSymbols ? "ABC" : "符号"
                onClicked: {
                    root.isSymbols = !root.isSymbols
                    root.isShifted = false
                }
            }

            KeyButton {
                Layout.fillWidth: true
                Layout.minimumWidth: 300
                text: "空格"
                onClicked: root.keyClicked(" ")
            }

            KeyButton {
                Layout.preferredWidth: 140
                Layout.fillWidth: false
                text: "完成"
                color: Theme.primaryColor
                onClicked: root.doneClicked()
            }

            KeyButton {
                Layout.preferredWidth: 90
                Layout.fillWidth: false
                text: "收起"
                onClicked: root.hideClicked()
            }
        }
    }

    // Key component
    component KeyButton : Rectangle {
        id: kb
        property string text: ""
        signal clicked()
        
        Layout.preferredHeight: 52
        radius: 8
        color: "#3D4859"
        
        Text {
            anchors.centerIn: parent
            text: kb.text
            color: "white"
            font.pixelSize: 18
            font.bold: true
        }
        
        MouseArea {
            anchors.fill: parent
            onPressed: kb.opacity = 0.7
            onReleased: kb.opacity = 1.0
            onClicked: kb.clicked()
        }
    }
}
