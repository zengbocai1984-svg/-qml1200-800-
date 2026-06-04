import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Item {
    id: root

    property real standardPef: 0.0
    property real correctionFactor: 1.0
    property string editValue: "1.000"
    property int curveType: 0
    property int curveParam: 0

    function boundedFactor(value) {
        if (isNaN(value))
            return 1.0
        return value > 0 ? value : 1.0
    }

    function reloadFactor() {
        if (appCore)
            correctionFactor = boundedFactor(appCore.getCurvePefCorrectionFactor(root.curveType, root.curveParam))
        editValue = correctionFactor.toFixed(3)
    }

    function appendKey(key) {
        if (key === "Back") {
            editValue = editValue.length > 0 ? editValue.substring(0, editValue.length - 1) : ""
            return
        }
        if (key === "." && editValue.indexOf(".") >= 0)
            return
        if (editValue === "0" && key !== ".")
            editValue = key
        else
            editValue += key
    }

    Component.onCompleted: reloadFactor()
    onCurveTypeChanged: reloadFactor()
    onCurveParamChanged: reloadFactor()

    Rectangle {
        id: debugButton
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.topMargin: 8
        anchors.rightMargin: 8
        width: 34
        height: 34
        radius: 17
        color: debugArea.pressed ? Qt.rgba(10 / 255, 132 / 255, 255 / 255, 0.18) : Qt.rgba(17 / 255, 24 / 255, 39 / 255, 0.08)
        border.color: Qt.rgba(17 / 255, 24 / 255, 39 / 255, 0.12)
        border.width: 1
        opacity: debugArea.containsMouse ? 1.0 : 0.62
        z: 20

        Image {
            anchors.centerIn: parent
            width: 18
            height: 18
            source: "qrc:/nav_settings.png"
            fillMode: Image.PreserveAspectFit
            opacity: 0.55
        }

        MouseArea {
            id: debugArea
            anchors.fill: parent
            hoverEnabled: true
            onClicked: {
                root.reloadFactor()
                pefPopup.open()
            }
        }

        ToolTip.visible: debugArea.containsMouse
        ToolTip.text: "PEF输出修正"
    }

    Popup {
        id: pefPopup
        x: Math.max(0, (root.width - width) / 2)
        y: Math.max(0, (root.height - height) / 2)
        width: 380
        height: 440
        modal: true
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        z: 1000
        padding: 0

        background: Rectangle {
            color: Theme.panelColor
            radius: Theme.defaultRadius
            border.color: Theme.primaryColor
            border.width: 1
        }

        contentItem: Item {
            clip: true

            Text {
                id: titleText
                anchors.top: parent.top
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.topMargin: 18
                text: "PEF校准修正系数"
                color: Theme.textMain
                font.bold: true
                font.pixelSize: 20
            }

            Row {
                id: pefInfoRow
                anchors.top: titleText.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.topMargin: 12
                anchors.leftMargin: 30
                anchors.rightMargin: 30
                height: 48
                spacing: 10

                Column {
                    width: (parent.width - parent.spacing) / 2
                    height: parent.height
                    spacing: 4
                    Text { text: "标准PEF"; color: Theme.textMuted; font.pixelSize: 12; height: 16 }
                    Text {
                        text: root.standardPef.toFixed(2) + " L/s"
                        color: Theme.textMain
                        font.bold: true
                        font.pixelSize: 22
                        height: 28
                    }
                }

                Column {
                    width: (parent.width - parent.spacing) / 2
                    height: parent.height
                    spacing: 4
                    Text { text: "输出PEF"; color: Theme.textMuted; font.pixelSize: 12; height: 16 }
                    Text {
                        text: (root.standardPef * root.boundedFactor(parseFloat(root.editValue))).toFixed(2) + " L/s"
                        color: Theme.primaryColor
                        font.bold: true
                        font.pixelSize: 22
                        height: 28
                    }
                }
            }

            Rectangle {
                id: valueBox
                anchors.top: pefInfoRow.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.topMargin: 12
                anchors.leftMargin: 30
                anchors.rightMargin: 30
                height: 50
                color: Theme.backgroundColor
                radius: Theme.defaultRadius
                border.color: Theme.borderDark

                Text {
                    anchors.centerIn: parent
                    text: root.editValue === "" ? "1.000" : root.editValue
                    color: Theme.primaryColor
                    font.bold: true
                    font.pixelSize: 28
                }
            }

            GridLayout {
                id: keypadGrid
                anchors.top: valueBox.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.topMargin: 12
                anchors.leftMargin: 30
                anchors.rightMargin: 30
                height: 168
                columns: 3
                rowSpacing: 8
                columnSpacing: 8

                Repeater {
                    model: ["1", "2", "3", "4", "5", "6", "7", "8", "9", ".", "0", "Back"]

                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 36
                        radius: 6
                        color: keyArea.pressed ? Theme.primaryColor : Theme.backgroundColor
                        border.color: Theme.borderDark

                        Text {
                            anchors.centerIn: parent
                            text: modelData === "Back" ? "Del" : modelData
                            color: keyArea.pressed ? "white" : Theme.textMain
                            font.bold: true
                            font.pixelSize: 16
                        }

                        MouseArea {
                            id: keyArea
                            anchors.fill: parent
                            onClicked: root.appendKey(modelData)
                        }
                    }
                }
            }

            Row {
                id: actionRow
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.leftMargin: 30
                anchors.rightMargin: 30
                anchors.bottomMargin: 18
                height: 44
                spacing: 10

                Rectangle {
                    width: (parent.width - 20) / 3
                    height: parent.height
                    radius: 6
                    color: defaultArea.pressed ? Qt.darker(Theme.backgroundColor, 1.08) : Theme.backgroundColor
                    border.color: Theme.borderDark
                    Text { anchors.centerIn: parent; text: "默认"; color: Theme.textMain; font.pixelSize: 18 }
                    MouseArea {
                        id: defaultArea
                        anchors.fill: parent
                        onClicked: root.editValue = "1.000"
                    }
                }

                Rectangle {
                    width: (parent.width - 20) / 3
                    height: parent.height
                    radius: 6
                    color: cancelArea.pressed ? Qt.darker(Theme.backgroundColor, 1.08) : Theme.backgroundColor
                    border.color: Theme.borderDark
                    Text { anchors.centerIn: parent; text: "取消"; color: Theme.textMain; font.pixelSize: 18 }
                    MouseArea {
                        id: cancelArea
                        anchors.fill: parent
                        onClicked: pefPopup.close()
                    }
                }

                Rectangle {
                    width: (parent.width - 20) / 3
                    height: parent.height
                    radius: 6
                    color: saveArea.pressed ? Qt.darker(Theme.primaryColor, 1.08) : Theme.primaryColor
                    border.color: Theme.primaryColor
                    Text { anchors.centerIn: parent; text: "保存"; color: "white"; font.pixelSize: 18; font.bold: true }
                    MouseArea {
                        id: saveArea
                        anchors.fill: parent
                        onClicked: {
                        root.correctionFactor = root.boundedFactor(parseFloat(root.editValue))
                        root.editValue = root.correctionFactor.toFixed(3)
                        if (appCore)
                            appCore.saveCurvePefCorrectionFactor(root.curveType, root.curveParam, root.correctionFactor)
                        pefPopup.close()
                        }
                    }
                }
            }
        }
    }
}
