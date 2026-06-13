import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Item {
    id: root

    property real standardPef: 0.0
    property real correctionFactor: 1.0
    property string editValue: "1.000"
    property int rampMs: 40
    property int holdMs: 80
    property string rampEditValue: "40"
    property string holdEditValue: "80"
    property string activeField: "factor"
    property int curveType: 0
    property int curveParam: 0

    function boundedFactor(value) {
        if (isNaN(value))
            return 1.0
        return value > 0 ? value : 1.0
    }

    function boundedMs(value, fallbackValue) {
        if (isNaN(value))
            return fallbackValue
        return Math.max(0, Math.min(1000, Math.round(value)))
    }

    function reloadFactor() {
        if (appCore) {
            correctionFactor = boundedFactor(appCore.getCurvePefCorrectionFactor(root.curveType, root.curveParam))
            rampMs = boundedMs(appCore.getCurvePefRampMs(root.curveType, root.curveParam), 40)
            holdMs = boundedMs(appCore.getCurvePefHoldMs(root.curveType, root.curveParam), 80)
        }
        editValue = correctionFactor.toFixed(3)
        rampEditValue = rampMs.toString()
        holdEditValue = holdMs.toString()
    }

    function setActiveText(value) {
        if (activeField === "factor")
            editValue = value
        else if (activeField === "ramp")
            rampEditValue = value
        else
            holdEditValue = value
    }

    function activeText() {
        if (activeField === "factor")
            return editValue
        if (activeField === "ramp")
            return rampEditValue
        return holdEditValue
    }

    function selectField(fieldName) {
        activeField = fieldName
    }

    function appendKey(key) {
        var text = activeText()
        if (key === "Back") {
            setActiveText(text.length > 0 ? text.substring(0, text.length - 1) : "")
            return
        }
        if (activeField !== "factor" && key === ".")
            return
        if (key === "." && text.indexOf(".") >= 0)
            return
        if (text === "0" && key !== ".")
            text = key
        else
            text += key
        setActiveText(text)
    }

    function commitActiveField() {
        if (activeField === "factor") {
            correctionFactor = boundedFactor(parseFloat(editValue))
            editValue = correctionFactor.toFixed(3)
        } else if (activeField === "ramp") {
            rampMs = boundedMs(parseInt(rampEditValue), rampMs)
            rampEditValue = rampMs.toString()
        } else {
            holdMs = boundedMs(parseInt(holdEditValue), holdMs)
            holdEditValue = holdMs.toString()
        }
    }

    function resetActiveField() {
        if (activeField === "factor") {
            editValue = "1.000"
        } else if (activeField === "ramp") {
            rampEditValue = "40"
        } else {
            holdEditValue = "80"
        }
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
                root.activeField = "factor"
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
        width: 420
        height: 560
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
                anchors.topMargin: 16
                text: "PEF校准参数"
                color: Theme.textMain
                font.bold: true
                font.pixelSize: 20
            }

            Row {
                id: pefInfoRow
                anchors.top: titleText.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.topMargin: 10
                anchors.leftMargin: 28
                anchors.rightMargin: 28
                height: 44
                spacing: 10

                Column {
                    width: (parent.width - parent.spacing) / 2
                    height: parent.height
                    spacing: 4
                    Text { text: "标准PEF"; color: Theme.textMuted; font.pixelSize: 12; height: 14 }
                    Text {
                        text: root.standardPef.toFixed(2) + " L/s"
                        color: Theme.textMain
                        font.bold: true
                        font.pixelSize: 20
                        height: 26
                    }
                }

                Column {
                    width: (parent.width - parent.spacing) / 2
                    height: parent.height
                    spacing: 4
                    Text { text: "输出PEF"; color: Theme.textMuted; font.pixelSize: 12; height: 14 }
                    Text {
                        text: (root.standardPef * root.boundedFactor(parseFloat(root.editValue))).toFixed(2) + " L/s"
                        color: Theme.primaryColor
                        font.bold: true
                        font.pixelSize: 20
                        height: 26
                    }
                }
            }

            Column {
                id: editPanel
                anchors.top: pefInfoRow.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.topMargin: 10
                anchors.leftMargin: 28
                anchors.rightMargin: 28
                spacing: 8

                Rectangle {
                    width: parent.width
                    height: 52
                    color: root.activeField === "factor" ? "#EAF4FF" : Theme.backgroundColor
                    radius: Theme.defaultRadius
                    border.color: root.activeField === "factor" ? Theme.primaryColor : Theme.borderDark
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        spacing: 10
                        Text { width: 130; anchors.verticalCenter: parent.verticalCenter; text: "修正系数"; color: Theme.textMuted; font.pixelSize: 16 }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: root.editValue === "" ? "1.000" : root.editValue
                            color: Theme.primaryColor
                            font.bold: true
                            font.pixelSize: 24
                        }
                    }
                    MouseArea { anchors.fill: parent; onClicked: root.selectField("factor") }
                }

                Rectangle {
                    width: parent.width
                    height: 52
                    color: root.activeField === "ramp" ? "#EAF4FF" : Theme.backgroundColor
                    radius: Theme.defaultRadius
                    border.color: root.activeField === "ramp" ? Theme.primaryColor : Theme.borderDark
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        spacing: 10
                        Text { width: 130; anchors.verticalCenter: parent.verticalCenter; text: "PEF上升时间"; color: Theme.textMuted; font.pixelSize: 16 }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: (root.rampEditValue === "" ? "0" : root.rampEditValue) + " ms"
                            color: Theme.primaryColor
                            font.bold: true
                            font.pixelSize: 24
                        }
                    }
                    MouseArea { anchors.fill: parent; onClicked: root.selectField("ramp") }
                }

                Rectangle {
                    width: parent.width
                    height: 52
                    color: root.activeField === "hold" ? "#EAF4FF" : Theme.backgroundColor
                    radius: Theme.defaultRadius
                    border.color: root.activeField === "hold" ? Theme.primaryColor : Theme.borderDark
                    Row {
                        anchors.fill: parent
                        anchors.leftMargin: 14
                        anchors.rightMargin: 14
                        spacing: 10
                        Text { width: 130; anchors.verticalCenter: parent.verticalCenter; text: "PEF保持时间"; color: Theme.textMuted; font.pixelSize: 16 }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: (root.holdEditValue === "" ? "0" : root.holdEditValue) + " ms"
                            color: Theme.primaryColor
                            font.bold: true
                            font.pixelSize: 24
                        }
                    }
                    MouseArea { anchors.fill: parent; onClicked: root.selectField("hold") }
                }
            }

            GridLayout {
                id: keypadGrid
                anchors.top: editPanel.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.topMargin: 12
                anchors.leftMargin: 28
                anchors.rightMargin: 28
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
                        opacity: (root.activeField !== "factor" && modelData === ".") ? 0.35 : 1.0

                        Text {
                            anchors.centerIn: parent
                            text: modelData === "Back" ? "删除" : modelData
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
                anchors.leftMargin: 28
                anchors.rightMargin: 28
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
                        onClicked: root.resetActiveField()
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
                            root.activeField = "factor"
                            root.commitActiveField()
                            root.activeField = "ramp"
                            root.commitActiveField()
                            root.activeField = "hold"
                            root.commitActiveField()
                            root.activeField = "factor"
                            if (appCore) {
                                appCore.saveCurvePefCorrectionFactor(root.curveType, root.curveParam, root.correctionFactor)
                                appCore.saveCurvePefTiming(root.curveType, root.curveParam, root.rampMs, root.holdMs)
                            }
                            pefPopup.close()
                        }
                    }
                }
            }
        }
    }
}
