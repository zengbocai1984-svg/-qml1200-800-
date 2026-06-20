import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."
import "../components"

Item {
    id: page
    width: 1280 - Theme.sidebarWidth
    height: 800

    property double selectedVolume: 1.0
    property double cylinderDiameter: 200.0
    property int calibrationSpeedRpm: appCore ? appCore.getVolumePositionSpeedRpm() : 200
    property var vcPoints: [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0]
    property int vcRepeatCount: 2
    property int currentRepeatIndex: 1
    property bool manualMode: false
    property double manualVolumeLiters: 3.0
    property double manualFlowLMin: 250.0
    property string manualEditField: ""
    property bool isRunning: false
    property bool resetting: appCore ? appCore.curveStartResetInProgress : false
    property bool coverExtended: appCore ? appCore.actuatorCoverExtended : false
    property bool pendingNextPointRun: false
    property double volumeCalibrationProgress: appCore ? appCore.volumeCalibrationProgress : 0.0
    property string volumeResetPromptMessage: ""
    property double screwLeadMm: 25.0
    property double totalReductionRatio: 3.99

    function allowedError(volume) {
        return Math.max(volume * 0.03, 0.050)
    }

    function activeVolume() {
        return manualMode ? manualVolumeLiters : selectedVolume
    }

    function speedRpmFromFlowLMin(flowLMin) {
        var pistonAreaMm2 = Math.PI * Math.pow(cylinderDiameter / 2.0, 2)
        var travelMmPerSecond = (flowLMin * 1000000.0 / 60.0) / pistonAreaMm2
        var motorRpm = (travelMmPerSecond / screwLeadMm) * totalReductionRatio * 60.0
        return Math.max(1, Math.min(6000, Math.round(motorRpm)))
    }

    function activeSpeedRpm() {
        return manualMode ? speedRpmFromFlowLMin(manualFlowLMin) : calibrationSpeedRpm
    }

    function openManualKeypad(fieldName, label, currentValue) {
        manualEditField = fieldName
        manualKeypad.targetLabel = label
        manualKeypad.currentValue = currentValue.toString()
        manualKeypad.allowSign = false
        manualKeypad.open()
    }

    function applyManualKeypadValue(value) {
        if (manualEditField === "volume") {
            manualVolumeLiters = Math.max(0.1, Math.min(10.0, value))
        } else if (manualEditField === "flow") {
            manualFlowLMin = Math.max(1.0, Math.min(600.0, value))
        }
        manualMode = true
        manualEditField = ""
    }

    function runSelectedVolume() {
        if (!appCore || isRunning || resetting)
            return
        isRunning = appCore.runCalibrationVolume(page.activeVolume(), page.cylinderDiameter, page.activeSpeedRpm())
    }

    function selectedPointIndex() {
        for (var i = 0; i < vcPoints.length; i++) {
            if (Math.abs(vcPoints[i] - selectedVolume) < 0.0001)
                return i
        }
        return -1
    }

    function nextPointIndex() {
        var currentIndex = selectedPointIndex()
        if (currentIndex < 0)
            return 0
        return (currentIndex + 1) % vcPoints.length
    }

    function resetRepeatIndex() {
        currentRepeatIndex = 1
    }

    function advanceRepeatOrSelectNextPoint() {
        manualMode = false
        if (selectedPointIndex() < 0) {
            selectedVolume = vcPoints[0]
            resetRepeatIndex()
            return
        }
        if (currentRepeatIndex < vcRepeatCount) {
            currentRepeatIndex += 1
            return
        }
        selectedVolume = vcPoints[nextPointIndex()]
        resetRepeatIndex()
    }

    function selectNextPointAndRun() {
        if (!appCore || isRunning || resetting)
            return
        advanceRepeatOrSelectNextPoint()
        pendingNextPointRun = true
        appCore.requestCalibration(page.activeSpeedRpm())
        if (!resetting)
            nextPointRunDelay.restart()
    }

    function runSelectedVolumeAfterReset() {
        if (!pendingNextPointRun || resetting || isRunning)
            return
        pendingNextPointRun = false
        runSelectedVolume()
    }

    Timer {
        id: nextPointRunDelay
        interval: 120
        repeat: false
        onTriggered: page.runSelectedVolumeAfterReset()
    }

    Connections {
        target: appCore
        function onSimulationFinished() {
            page.isRunning = false
        }
        function onVolumeResetPromptRequested(message) {
            page.isRunning = false
            page.volumeResetPromptMessage = message
            volumeResetPromptDialog.open()
        }
        function onCurveStartResetInProgressChanged(inProgress) {
            if (!inProgress && page.pendingNextPointRun)
                nextPointRunDelay.restart()
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.backgroundColor
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 18

        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 54
            spacing: 18

            Text {
                text: "VC 肺活量校准"
                color: Theme.textMain
                font.pixelSize: Theme.fontSizeTitle
                font.bold: true
            }

            Text {
                text: (page.manualMode ? "手动 " + page.activeVolume().toFixed(2) + " L" : "1-10 L") + "    ±3% 或 ±0.050 L，取其大者"
                color: Theme.primaryColor
                font.pixelSize: 20
                Layout.alignment: Qt.AlignVCenter
            }

            Item { Layout.fillWidth: true }

            Text {
                text: "推荐速度 250 L/min"
                color: Theme.textMuted
                font.pixelSize: 18
                Layout.alignment: Qt.AlignVCenter
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 54
            color: Theme.panelColor
            radius: Theme.defaultRadius
            border.color: Theme.borderDark

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 12

                Rectangle {
                    Layout.preferredWidth: 92
                    Layout.preferredHeight: 34
                    radius: 17
                    color: page.manualMode ? "transparent" : Theme.primaryColor
                    border.color: page.manualMode ? Theme.borderDark : Theme.primaryColor
                    Text {
                        anchors.centerIn: parent
                        text: "标准点"
                        color: page.manualMode ? Theme.textMuted : "white"
                        font.pixelSize: 17
                        font.bold: !page.manualMode
                    }
                    MouseArea {
                        anchors.fill: parent
                        enabled: !page.isRunning && !page.resetting
                        onClicked: {
                            page.manualMode = false
                            page.resetRepeatIndex()
                        }
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 92
                    Layout.preferredHeight: 34
                    radius: 17
                    color: page.manualMode ? Theme.primaryColor : "transparent"
                    border.color: page.manualMode ? Theme.primaryColor : Theme.borderDark
                    Text {
                        anchors.centerIn: parent
                        text: "手动"
                        color: page.manualMode ? "white" : Theme.textMuted
                        font.pixelSize: 17
                        font.bold: page.manualMode
                    }
                    MouseArea {
                        anchors.fill: parent
                        enabled: !page.isRunning && !page.resetting
                        onClicked: page.manualMode = true
                    }
                }

                Item { Layout.fillWidth: true }

                Repeater {
                    model: [
                        { field: "volume", label: "容量", value: page.manualVolumeLiters.toFixed(2), unit: "L" },
                        { field: "flow", label: "速度", value: page.manualFlowLMin.toFixed(0), unit: "L/min" }
                    ]

                    RowLayout {
                        spacing: 6
                        Text {
                            text: modelData.label
                            color: Theme.textMuted
                            font.pixelSize: 16
                        }
                        Rectangle {
                            Layout.preferredWidth: 96
                            Layout.preferredHeight: 36
                            radius: 6
                            color: Theme.backgroundColor
                            border.color: page.manualMode ? Theme.primaryColor : Theme.borderDark
                            Text {
                                anchors.centerIn: parent
                                text: modelData.value
                                color: Theme.textMain
                                font.pixelSize: 18
                                font.bold: true
                            }
                            MouseArea {
                                anchors.fill: parent
                                enabled: !page.isRunning && !page.resetting
                                onClicked: page.openManualKeypad(modelData.field, modelData.label, modelData.value)
                            }
                        }
                        Text {
                            text: modelData.unit
                            color: Theme.textMuted
                            font.pixelSize: 15
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.defaultRadius
            color: Theme.panelColor
            border.color: Theme.borderDark

            RowLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 16

                Rectangle {
                    id: vcTablePanel
                    Layout.preferredWidth: 510
                    Layout.fillHeight: true
                    radius: 8
                    color: Theme.backgroundColor
                    border.color: Theme.borderDark

                    GridLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        columns: 3
                        rowSpacing: 0
                        columnSpacing: 0
                        Layout.alignment: Qt.AlignHCenter

                        Repeater {
                            model: ["标称肺活量", "最大允许误差", "次数"]
                            Rectangle {
                                width: 162
                                height: 38
                                color: Theme.primaryColor
                                border.color: Theme.borderDark
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData
                                    color: "white"
                                    font.pixelSize: 16
                                    font.bold: true
                                }
                            }
                        }

                        Repeater {
                            model: page.vcPoints.length * 3
                            Rectangle {
                                property int rowIndex: Math.floor(index / 3)
                                property int colIndex: index % 3
                                property double volumeValue: page.vcPoints[rowIndex]
                                width: 162
                                height: 39
                                color: page.selectedVolume === volumeValue ? "#D9F5FF" : "transparent"
                                border.color: page.selectedVolume === volumeValue ? Theme.primaryColor : Theme.borderDark

                                Text {
                                    anchors.centerIn: parent
                                    text: parent.colIndex === 0
                                          ? parent.volumeValue.toFixed(2) + " L"
                                          : parent.colIndex === 1
                                            ? "±" + page.allowedError(parent.volumeValue).toFixed(3) + " L"
                                            : page.vcRepeatCount + "次"
                                    color: Theme.textMain
                                    font.pixelSize: parent.colIndex === 2 ? 14 : 17
                                    font.bold: page.selectedVolume === parent.volumeValue
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        page.manualMode = false
                                        page.selectedVolume = parent.volumeValue
                                        page.resetRepeatIndex()
                                    }
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    id: vcStatusPanel
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    radius: 8
                    color: Theme.backgroundColor
                    border.color: Theme.borderDark

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 16

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            columnSpacing: 24
                            rowSpacing: 14

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Text { text: "当前项目"; color: Theme.textMuted; font.pixelSize: 17; Layout.alignment: Qt.AlignHCenter }
                                Text { text: page.activeVolume().toFixed(2) + " L"; color: Theme.textMain; font.pixelSize: 28; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Text { text: "判定限"; color: Theme.textMuted; font.pixelSize: 17; Layout.alignment: Qt.AlignHCenter }
                                Text { text: "±" + page.allowedError(page.activeVolume()).toFixed(3) + " L"; color: Theme.primaryColor; font.pixelSize: 26; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Text { text: "当前次数"; color: Theme.textMuted; font.pixelSize: 17; Layout.alignment: Qt.AlignHCenter }
                                Text { text: page.manualMode ? "-" : page.currentRepeatIndex + "/" + page.vcRepeatCount; color: Theme.primaryColor; font.pixelSize: 26; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                Text { text: "运行状态"; color: Theme.textMuted; font.pixelSize: 17; Layout.alignment: Qt.AlignHCenter }
                                Text { text: resetting ? "复位中" : (isRunning ? "运行中" : "待机"); color: isRunning ? Theme.accentGreen : Theme.textMain; font.pixelSize: 26; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            Text {
                                text: "运行进度"
                                color: Theme.textMuted
                                font.pixelSize: 16
                            }

                            Rectangle {
                                id: volumeProgressBar
                                Layout.fillWidth: true
                                Layout.preferredHeight: 20
                                radius: 10
                                color: "#E8EEF7"
                                border.color: Theme.borderDark
                                clip: true

                                Rectangle {
                                    height: parent.height
                                    width: parent.width * Math.max(0.0, Math.min(1.0, page.volumeCalibrationProgress))
                                    radius: parent.radius
                                    color: Theme.primaryColor
                                }
                            }

                            Text {
                                text: Math.round(Math.max(0.0, Math.min(1.0, page.volumeCalibrationProgress)) * 100) + "%"
                                color: Theme.textMain
                                font.pixelSize: 20
                                font.bold: true
                                Layout.alignment: Qt.AlignRight
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 118
                            radius: 8
                            color: Theme.panelColor
                            border.color: Theme.borderDark

                            ColumnLayout {
                                anchors.fill: parent
                                anchors.margins: 14
                                spacing: 10

                                Text {
                                    text: "下一点按当前次数设置，依次执行全部 VC 测量点。"
                                    color: Theme.textMain
                                    font.pixelSize: 16
                                    wrapMode: Text.WordWrap
                                }

                                Text {
                                    text: "手动模式用于单独验证指定容量和速度，不参与标准点计次。"
                                    color: Theme.textMuted
                                    font.pixelSize: 15
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }

                        Item { Layout.fillHeight: true }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 96
            radius: Theme.defaultRadius
            color: Theme.panelColor
            border.color: Theme.borderDark

            RowLayout {
                anchors.fill: parent
                anchors.margins: 16
                spacing: 14

                Item { Layout.fillWidth: true }

                Rectangle {
                    Layout.preferredWidth: 132
                    Layout.preferredHeight: 58
                    radius: height / 2
                    color: startMouse.pressed ? Qt.darker(Theme.primaryColor, 1.15) : Theme.primaryColor
                    opacity: (!isRunning && !resetting) ? 1.0 : 0.45
                    Text {
                        anchors.centerIn: parent
                        text: isRunning ? "运行中" : "开始"
                        color: "white"
                        font.pixelSize: 18
                        font.bold: true
                    }
                    MouseArea {
                        id: startMouse
                        anchors.fill: parent
                        enabled: !isRunning && !resetting
                        onClicked: page.runSelectedVolume()
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 132
                    Layout.preferredHeight: 58
                    radius: height / 2
                    color: nextPointMouse.pressed ? Qt.rgba(10, 132, 255, 0.12) : "transparent"
                    border.color: Theme.primaryColor
                    border.width: 1.5
                    opacity: (!isRunning && !resetting && !pendingNextPointRun) ? 1.0 : 0.45
                    Text {
                        anchors.centerIn: parent
                        text: pendingNextPointRun ? "复位中" : "下一点"
                        color: Theme.primaryColor
                        font.pixelSize: 18
                        font.bold: true
                    }
                    MouseArea {
                        id: nextPointMouse
                        anchors.fill: parent
                        enabled: !isRunning && !resetting && !pendingNextPointRun
                        onClicked: page.selectNextPointAndRun()
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 132
                    Layout.preferredHeight: 58
                    radius: height / 2
                    color: stopMouse.pressed ? Qt.rgba(1, 1, 1, 0.05) : "transparent"
                    border.color: isRunning ? "#FF4D4F" : Theme.textMuted
                    border.width: 1.5
                    Text {
                        anchors.centerIn: parent
                        text: "停止"
                        color: isRunning ? "#FF4D4F" : Theme.textMuted
                        font.pixelSize: 18
                        font.bold: true
                    }
                    MouseArea {
                        id: stopMouse
                        anchors.fill: parent
                        onClicked: {
                            if (appCore) appCore.stopMotor()
                            page.isRunning = false
                        }
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 132
                    Layout.preferredHeight: 58
                    radius: height / 2
                    color: resetMouse.pressed ? Qt.rgba(1, 1, 1, 0.05) : "transparent"
                    border.color: Theme.textMuted
                    border.width: 1.5
                    Text {
                        anchors.centerIn: parent
                        text: resetting ? "复位中" : "复位"
                        color: Theme.textMuted
                        font.pixelSize: 18
                        font.bold: true
                    }
                    MouseArea {
                        id: resetMouse
                        anchors.fill: parent
                        enabled: !resetting
                        onClicked: {
                            page.isRunning = false
                            if (appCore) appCore.requestCalibration(page.activeSpeedRpm())
                        }
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 168
                    Layout.preferredHeight: 58
                    radius: height / 2
                    color: (isRunning || resetting) ? Theme.textMuted : (coverExtended ? "#7B61FF" : "#3498DB")
                    opacity: (isRunning || resetting) ? 0.45 : (coverMouse.pressed ? 0.85 : 1.0)
                    Text {
                        anchors.centerIn: parent
                        text: (isRunning || resetting) ? "运行中禁用" : (coverExtended ? "收回保护罩" : "伸出保护罩")
                        color: "white"
                        font.pixelSize: 16
                        font.bold: true
                    }
                    MouseArea {
                        id: coverMouse
                        anchors.fill: parent
                        enabled: !isRunning && !resetting
                        onClicked: {
                            if (!appCore) return
                            if (coverExtended) retractActuatorConfirmDialog.open()
                            else appCore.actuatorExtend()
                        }
                    }
                }
            }
        }
    }

    Dialog {
        id: retractActuatorConfirmDialog
        modal: true
        closePolicy: Popup.NoAutoClose
        z: 2500
        x: (page.width - width) / 2
        y: (page.height - height) / 2
        width: 430

        background: Rectangle {
            color: Theme.panelColor
            radius: 8
            border.color: Theme.borderDark
            border.width: 1
        }

        contentItem: ColumnLayout {
            spacing: 18
            Text {
                text: "确认收回保护罩？"
                color: Theme.textMain
                font.pixelSize: 22
                font.bold: true
                Layout.alignment: Qt.AlignHCenter
            }
            Text {
                text: "确认后设备会先停止运行，再收回保护罩。"
                color: Theme.textMuted
                font.pixelSize: 16
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                spacing: 18
                Button {
                    text: "取消"
                    onClicked: retractActuatorConfirmDialog.close()
                }
                Button {
                    text: "确认"
                    onClicked: {
                        retractActuatorConfirmDialog.close()
                        if (appCore) appCore.actuatorRetract()
                    }
                }
            }
        }
    }

    Dialog {
        id: volumeResetPromptDialog
        modal: true
        closePolicy: Popup.NoAutoClose
        z: 2500
        x: (page.width - width) / 2
        y: (page.height - height) / 2
        width: 460

        background: Rectangle {
            color: Theme.panelColor
            radius: 8
            border.color: Theme.borderDark
            border.width: 1
        }

        contentItem: ColumnLayout {
            spacing: 18
            Text {
                text: "请先复位"
                color: Theme.textMain
                font.pixelSize: 22
                font.bold: true
                Layout.alignment: Qt.AlignHCenter
            }
            Text {
                text: page.volumeResetPromptMessage
                color: Theme.textMuted
                font.pixelSize: 16
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Button {
                Layout.alignment: Qt.AlignHCenter
                text: "知道了"
                onClicked: volumeResetPromptDialog.close()
            }
        }
    }

    NumericKeypadPopup {
        id: manualKeypad
        onAccepted: page.applyManualKeypadValue(value)
        onCancelled: page.manualEditField = ""
    }
}
