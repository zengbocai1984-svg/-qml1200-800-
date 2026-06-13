import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Item {
    id: calibrationPage
    width: 1280 - Theme.sidebarWidth
    height: 800

    property var params: ({
        oneSpeedValue: 1229,
        oneCricleValue: 40700,
        controlPeriod: 10,
        positionKp: 0.0005,
        maxCorrection: 0.5,
        positionReadInterval: 5,
        smoothingCritical: 0.30,
        volumeTravelCorrectionFactor: 1.0000,
        volumeTravelLinearSlope: 1.0000,
        volumeTravelLinearOffsetMm: 0.00,
        volumeStartForwardOffsetMm: 20.0,
        curveResetInhaleOffsetMm: 20.0,
        positiveLimitPosition: 0,
        negativeLimitPosition: 0,
        softwarePositiveLimitPosition: 0,
        softwareNegativeLimitPosition: 0,
        driveSpeedAccelMs: 200,
        driveSpeedDecelMs: 200
    })

    property int motorSpeed: 300

    property var motorStatus: ({
        position: 0,
        rawPosition: 0,
        positionValid: true,
        positionInConfiguredRange: true,
        positionError: "",
        speed: 0,
        posLimit: false,
        negLimit: false,
        connected: false
    })

    property var actuatorLimitStatus: ({
        ok: false,
        extendedActive: false,
        retractedActive: false,
        extendedRaw: -1,
        retractedRaw: -1,
        extendedGpio: 235,
        retractedGpio: 243
    })

    function loadCalibrationParams() {
        var nextParams = {}
        for (var key in params) {
            nextParams[key] = params[key]
        }
        var loadedParams = appCore.getCalibrationParams()
        if (loadedParams) {
            for (var loadedKey in loadedParams) {
                nextParams[loadedKey] = loadedParams[loadedKey]
            }
        }
        params = nextParams
    }

    function setCalibrationParam(name, value, saveNow) {
        var nextParams = {}
        for (var key in params) {
            nextParams[key] = params[key]
        }
        nextParams[name] = value
        params = nextParams
        if (saveNow === undefined || saveNow) {
            appCore.saveCalibrationParams(params)
            loadCalibrationParams()
        }
    }

    function clampManualSpeed(value) {
        var rounded = Math.round(Number(value) / 10) * 10
        if (isNaN(rounded)) {
            rounded = 300
        }
        return Math.max(100, Math.min(500, rounded))
    }

    function adjustManualSpeed(delta) {
        motorSpeed = clampManualSpeed(motorSpeed + delta)
    }


    Timer {
        id: statusTimer
        interval: 500
        running: true
        repeat: true
        onTriggered: {
            motorStatus = appCore.getMotorStatus()
            actuatorLimitStatus = appCore.getActuatorLimitStatus()
        }
    }

    Component.onCompleted: {
        loadCalibrationParams()
        actuatorLimitStatus = appCore.getActuatorLimitStatus()
    }


    Rectangle {
        anchors.fill: parent
        color: Theme.backgroundColor
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 24

        // LEFT COLUMN: Status & Params
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 24

            // MOTOR STATUS CARD
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 220
                color: Theme.panelColor
                radius: Theme.defaultRadius
                border.color: Theme.borderDark

                ColumnLayout {
                    anchors.fill: parent; anchors.margins: 20
                    spacing: 16
                    Text { text: "电机实时状态"; color: Theme.primaryColor; font.bold: true; font.pixelSize: 16 }

                    // Row 1: position + speed stacked vertically
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "当前绝对位置"; color: Theme.textMuted; font.pixelSize: 12; Layout.fillWidth: true }
                            Text {
                                text: motorStatus.connected ? motorStatus.position : "---"
                                color: motorStatus.positionValid === false
                                       ? "#C62828"
                                       : (motorStatus.positionInConfiguredRange === false ? "#FF9F43" : Theme.textMain)
                                font.bold: true; font.pixelSize: 20
                                horizontalAlignment: Text.AlignRight
                            }
                        }
                        Text {
                            Layout.fillWidth: true
                            visible: motorStatus.connected && motorStatus.positionError !== ""
                            text: motorStatus.positionError
                            color: motorStatus.positionValid === false ? "#C62828" : "#FF9F43"
                            font.pixelSize: 10
                            wrapMode: Text.WordWrap
                        }
                        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderDark; opacity: 0.5 }
                        RowLayout {
                            Layout.fillWidth: true
                            Text { text: "当前转速 (RPM)"; color: Theme.textMuted; font.pixelSize: 12; Layout.fillWidth: true }
                            Text {
                                text: motorStatus.connected ? motorStatus.speed : "---"
                                color: Theme.primaryColor; font.bold: true; font.pixelSize: 20
                                horizontalAlignment: Text.AlignRight
                            }
                        }
                    }

                    // Row 2: limit switch (full width)
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 16
                        Text { text: "限位开关"; color: Theme.textMuted; font.pixelSize: 12; Layout.alignment: Qt.AlignVCenter }
                        Rectangle {
                            Layout.fillWidth: true; height: 32; radius: 16
                            color: (motorStatus.posLimit || motorStatus.negLimit) ? "#FF4D4D" : "#2DCE89"
                            Text {
                                anchors.centerIn: parent
                                text: (motorStatus.posLimit || motorStatus.negLimit) ? "限位触发" : "状态正常"
                                color: "white"; font.bold: true; font.pixelSize: 12
                            }
                        }
                    }
                }
            }

            // CALIBRATION PARAMETERS GRID
            Text { text: "校准参数配置"; color: Theme.textMain; font.bold: true; font.pixelSize: 16 }

            Flickable {
                id: paramFlick
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: width
                contentHeight: paramGrid.implicitHeight
                boundsBehavior: Flickable.StopAtBounds
                interactive: contentHeight > height
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                GridLayout {
                    id: paramGrid
                    width: paramFlick.width - 10
                    columns: 2
                    rowSpacing: 12
                    columnSpacing: 12

                    ParamInput {
                        label: "正向软件限位"
                        value: params.softwarePositiveLimitPosition
                        unit: "绝对值"
                        onEdited: setCalibrationParam("softwarePositiveLimitPosition", Math.round(newVal), true)
                    }
                    ParamInput {
                        label: "反向软件限位"
                        value: params.softwareNegativeLimitPosition
                        unit: "绝对值"
                        onEdited: setCalibrationParam("softwareNegativeLimitPosition", Math.round(newVal), true)
                    }
                    ParamInput {
                        label: "容积行程修正"
                        value: params.volumeTravelCorrectionFactor.toFixed(4)
                        unit: "倍"
                        allowSign: false
                        onEdited: setCalibrationParam("volumeTravelCorrectionFactor", newVal)
                    }
                    ParamInput {
                        label: "行程线性斜率"
                        value: params.volumeTravelLinearSlope.toFixed(4)
                        unit: ""
                        allowSign: false
                        onEdited: setCalibrationParam("volumeTravelLinearSlope", newVal)
                    }
                    ParamInput {
                        label: "行程固定偏移"
                        value: params.volumeTravelLinearOffsetMm.toFixed(2)
                        unit: "mm"
                        onEdited: setCalibrationParam("volumeTravelLinearOffsetMm", newVal)
                    }
                    ParamInput {
                        label: "容积复位前移"
                        value: params.volumeStartForwardOffsetMm.toFixed(1)
                        unit: "mm"
                        onEdited: setCalibrationParam("volumeStartForwardOffsetMm", newVal)
                    }
                    ParamInput {
                        label: "曲线复位前移"
                        value: params.curveResetInhaleOffsetMm.toFixed(1)
                        unit: "mm"
                        allowSign: false
                        onEdited: setCalibrationParam("curveResetInhaleOffsetMm", newVal)
                    }
                    ParamInput {
                        label: "前进限位编码"
                        value: params.positiveLimitPosition
                        unit: "绝对值"
                        onEdited: setCalibrationParam("positiveLimitPosition", Math.round(newVal), true)
                    }
                    ParamInput {
                        label: "后退限位编码"
                        value: params.negativeLimitPosition
                        unit: "绝对值"
                        onEdited: setCalibrationParam("negativeLimitPosition", Math.round(newVal), true)
                    }
                    ParamInput {
                        label: "速度加速时间"
                        value: params.driveSpeedAccelMs
                        unit: "ms"
                        allowSign: false
                        onEdited: setCalibrationParam("driveSpeedAccelMs", Math.round(newVal), true)
                    }
                    ParamInput {
                        label: "速度减速时间"
                        value: params.driveSpeedDecelMs
                        unit: "ms"
                        allowSign: false
                        onEdited: setCalibrationParam("driveSpeedDecelMs", Math.round(newVal), true)
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.columnSpan: 2
                        Layout.preferredHeight: 56
                        radius: 8
                        color: driveDynamicsMA.pressed ? Qt.darker("#1E90FF", 1.12) : "#1E90FF"
                        border.color: "#1E90FF"
                        border.width: 1
                        Row {
                            anchors.centerIn: parent
                            spacing: 8
                            Text { text: "下载"; color: "white"; font.bold: true; font.pixelSize: 16 }
                            Text { text: "下发驱动器速度参数"; color: "white"; font.bold: true; font.pixelSize: 16 }
                        }
                        MouseArea {
                            id: driveDynamicsMA
                            anchors.fill: parent
                            onClicked: {
                                appCore.saveCalibrationParams(params)
                                appCore.applyDriveSpeedDynamics()
                            }
                        }
                    }
                }
            }
        }

        // RIGHT COLUMN: Controls & Logs
        ColumnLayout {
            Layout.preferredWidth: 230
            Layout.fillHeight: true
            spacing: 24

            // ACTION BUTTONS
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Theme.panelColor
                radius: Theme.defaultRadius
                border.color: Theme.borderDark

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 16
                    Text { text: "手动操作"; color: Theme.textMain; font.bold: true; font.pixelSize: 16 }
                    
                    // ─── 运动控制 ───────────────────
                    Text { text: "运动控制"; color: Theme.textMuted; font.pixelSize: 12; font.weight: Font.Medium }

                    // Speed slider
                    Column {
                        Layout.fillWidth: true
                        spacing: 6

                        RowLayout {
                            width: parent.width
                            Text { 
                                text: "速度 (RPM)"
                                color: Theme.textMuted
                                font.pixelSize: 12 
                            }
                            Item { Layout.fillWidth: true }
                            Rectangle {
                                id: speedValueButton
                                width: 86; height: 38; radius: 8
                                color: Theme.primaryColor
                                Text { 
                                    anchors.centerIn: parent
                                    text: motorSpeed + " RPM"
                                    color: "white"
                                    font.bold: true
                                    font.pixelSize: 13
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    onClicked: {
                                        keypad.targetLabel = "手动速度"
                                        keypad.currentValue = motorSpeed.toString()
                                        keypad.targetParam = calibrationPage
                                        keypad.allowSign = false
                                        keypad.callback = function(newVal) {
                                            motorSpeed = clampManualSpeed(newVal)
                                        }
                                        keypad.open()
                                    }
                                }
                            }
                        }

                        Row {
                            width: parent.width
                            spacing: 8
                            Rectangle {
                                width: 48; height: 44; radius: 8
                                color: speedMinusMA.pressed ? Theme.primaryColor : Theme.backgroundColor
                                border.color: Theme.primaryColor
                                border.width: 1
                                Text {
                                    anchors.centerIn: parent
                                    text: "-"
                                    color: speedMinusMA.pressed ? "white" : Theme.primaryColor
                                    font.pixelSize: 24
                                    font.bold: true
                                }
                                MouseArea {
                                    id: speedMinusMA
                                    anchors.fill: parent
                                    onClicked: adjustManualSpeed(-10)
                                }
                            }

                            Slider {
                                id: speedSlider
                                width: parent.width - 112
                                height: 44
                                from: 100
                                to: 500
                                stepSize: 10
                                value: motorSpeed
                                onValueChanged: motorSpeed = clampManualSpeed(value)

                                background: Rectangle {
                                    x: speedSlider.leftPadding
                                    y: speedSlider.topPadding + speedSlider.availableHeight / 2 - height / 2
                                    width: speedSlider.availableWidth
                                    height: 10
                                    radius: 5
                                    color: Theme.backgroundColor
                                    border.color: Theme.borderDark

                                    Rectangle {
                                        width: speedSlider.visualPosition * parent.width
                                        height: parent.height
                                        color: Theme.primaryColor
                                        radius: 3
                                    }
                                }

                                handle: Rectangle {
                                    x: speedSlider.leftPadding + speedSlider.visualPosition * (speedSlider.availableWidth - width)
                                    y: speedSlider.topPadding + speedSlider.availableHeight / 2 - height / 2
                                    width: 34; height: 34; radius: 17
                                    color: Theme.primaryColor
                                    border.color: "white"
                                    border.width: 2
                                }
                            }

                            Rectangle {
                                width: 48; height: 44; radius: 8
                                color: speedPlusMA.pressed ? Theme.primaryColor : Theme.backgroundColor
                                border.color: Theme.primaryColor
                                border.width: 1
                                Text {
                                    anchors.centerIn: parent
                                    text: "+"
                                    color: speedPlusMA.pressed ? "white" : Theme.primaryColor
                                    font.pixelSize: 24
                                    font.bold: true
                                }
                                MouseArea {
                                    id: speedPlusMA
                                    anchors.fill: parent
                                    onClicked: adjustManualSpeed(10)
                                }
                            }
                        }
                    }

                    // 前进 / 停止 / 后退 / 复位
                    Row {
                        Layout.fillWidth: true
                        spacing: 8
                        // 前进
                        Rectangle {
                            width: (parent.width - 24) / 4; height: 64; radius: 8
                            scale: forwardMA.pressed ? 0.92 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }
                            color: forwardMA.pressed ? Qt.darker("#2DCE89", 1.2) : "#2DCE89"
                            border.color: "#2DCE89"; border.width: 1
                            Column { anchors.centerIn: parent; spacing: 4
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "◀"; color: "white"; font.pixelSize: 24; font.bold: true }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "前进"; color: "white"; font.pixelSize: 14; font.bold: true }
                            }
                            MouseArea { 
                                id: forwardMA
                                anchors.fill: parent
                                onPressed: { appCore.motorForward(motorSpeed) }
                                onReleased: { appCore.stopMotor() }
                                onCanceled: { appCore.stopMotor() }
                            }
                        }
                        // 停止
                        Rectangle {
                            width: (parent.width - 24) / 4; height: 64; radius: 8
                            scale: stopMA.pressed ? 0.92 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }
                            color: stopMA.pressed ? Qt.darker("#FF4D4D", 1.2) : "#FF4D4D"
                            border.color: "#FF4D4D"; border.width: 1
                            Column { anchors.centerIn: parent; spacing: 4
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "■"; color: "white"; font.pixelSize: 24; font.bold: true }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "停止"; color: "white"; font.pixelSize: 14; font.bold: true }
                            }
                            MouseArea { 
                                id: stopMA
                                anchors.fill: parent
                                onClicked: appCore.stopMotor()
                            }
                        }
                        // 后退
                        Rectangle {
                            width: (parent.width - 24) / 4; height: 64; radius: 8
                            scale: backMA.pressed ? 0.92 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }
                            color: backMA.pressed ? Qt.darker("#FF9F43", 1.2) : "#FF9F43"
                            border.color: "#FF9F43"; border.width: 1
                            Column { anchors.centerIn: parent; spacing: 4
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "▶"; color: "white"; font.pixelSize: 24; font.bold: true }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "后退"; color: "white"; font.pixelSize: 14; font.bold: true }
                            }
                            MouseArea { 
                                id: backMA
                                anchors.fill: parent
                                onPressed: { appCore.motorBackward(motorSpeed) }
                                onReleased: { appCore.stopMotor() }
                                onCanceled: { appCore.stopMotor() }
                            }
                        }
                        // 复位
                        Rectangle {
                            width: (parent.width - 24) / 4; height: 64; radius: 8
                            scale: resetMA.pressed ? 0.92 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }
                            
                            color: resetMA.pressed ? Theme.primaryColor : Theme.backgroundColor
                            border.color: Theme.primaryColor; border.width: 1
                            Column { anchors.centerIn: parent; spacing: 4
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "↻"; color: resetMA.pressed ? "white" : Theme.primaryColor; font.pixelSize: 26; font.bold: true }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "复位"; color: resetMA.pressed ? "white" : Theme.primaryColor; font.pixelSize: 14; font.bold: true }
                            }
                            MouseArea { 
                                id: resetMA
                                anchors.fill: parent
                                onClicked: appCore.motorReset()
                            }
                        }
                    }

                    // 使能 / 失能
                    Row {
                        Layout.fillWidth: true
                        spacing: 8

                        Rectangle {
                            width: (parent.width - 8) / 2; height: 52; radius: 8
                            scale: enableMA.pressed ? 0.94 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }
                            color: enableMA.pressed ? Qt.darker("#1E90FF", 1.15) : "#1E90FF"
                            border.color: "#1E90FF"; border.width: 1
                            Row {
                                anchors.centerIn: parent
                                spacing: 8
                                Text { text: "●"; color: "white"; font.pixelSize: 18; font.bold: true }
                                Text { text: "使能"; color: "white"; font.pixelSize: 15; font.bold: true }
                            }
                            MouseArea {
                                id: enableMA
                                anchors.fill: parent
                                onClicked: appCore.motorEnable()
                            }
                        }

                        Rectangle {
                            width: (parent.width - 8) / 2; height: 52; radius: 8
                            scale: disableMA.pressed ? 0.94 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }
                            color: disableMA.pressed ? Qt.darker("#6C757D", 1.15) : "#6C757D"
                            border.color: "#6C757D"; border.width: 1
                            Row {
                                anchors.centerIn: parent
                                spacing: 8
                                Text { text: "○"; color: "white"; font.pixelSize: 18; font.bold: true }
                                Text { text: "失能"; color: "white"; font.pixelSize: 15; font.bold: true }
                            }
                            MouseArea {
                                id: disableMA
                                anchors.fill: parent
                                onClicked: appCore.motorDisable()
                            }
                        }
                    }

                    // ─── 推杆控制 ───────────────────
                    Text { text: "推杆控制"; color: Theme.textMuted; font.pixelSize: 12; font.weight: Font.Medium }

                    Row {
                        Layout.fillWidth: true
                        spacing: 8

                        Rectangle {
                            width: (parent.width - 16) / 3; height: 56; radius: 8
                            scale: actuatorExtendMA.pressed ? 0.92 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }
                            color: actuatorExtendMA.pressed ? Qt.darker("#3498DB", 1.2) : "#3498DB"
                            border.color: "#3498DB"; border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: "伸出"
                                color: "white"
                                font.bold: true
                                font.pixelSize: 15
                            }
                            MouseArea {
                                id: actuatorExtendMA
                                anchors.fill: parent
                                onClicked: appCore.actuatorExtend()
                            }
                        }

                        Rectangle {
                            width: (parent.width - 16) / 3; height: 56; radius: 8
                            scale: actuatorRetractMA.pressed ? 0.92 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }
                            color: actuatorRetractMA.pressed ? Qt.darker("#7B61FF", 1.2) : "#7B61FF"
                            border.color: "#7B61FF"; border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: "收缩"
                                color: "white"
                                font.bold: true
                                font.pixelSize: 15
                            }
                            MouseArea {
                                id: actuatorRetractMA
                                anchors.fill: parent
                                onClicked: retractActuatorConfirmDialog.open()
                            }
                        }

                        Rectangle {
                            width: (parent.width - 16) / 3; height: 56; radius: 8
                            scale: actuatorStopMA.pressed ? 0.92 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }
                            color: actuatorStopMA.pressed ? Qt.darker("#FF4D4D", 1.2) : "#FF4D4D"
                            border.color: "#FF4D4D"; border.width: 1
                            Text {
                                anchors.centerIn: parent
                                text: "停止"
                                color: "white"
                                font.bold: true
                                font.pixelSize: 15
                            }
                            MouseArea {
                                id: actuatorStopMA
                                anchors.fill: parent
                                onClicked: appCore.actuatorStop()
                            }
                        }
                    }

                    Column {
                        Layout.fillWidth: true
                        spacing: 6

                        Row {
                            width: parent.width
                            spacing: 8

                            Rectangle {
                                width: (parent.width - 8) / 2; height: 44; radius: 8
                                color: actuatorLimitStatus.extendedActive ? "#2DCE89" : Theme.backgroundColor
                                border.color: actuatorLimitStatus.extendedActive ? "#2DCE89" : Theme.borderDark
                                Column {
                                    anchors.centerIn: parent
                                    spacing: 2
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "伸出到位"
                                        color: actuatorLimitStatus.extendedActive ? "white" : Theme.textMain
                                        font.pixelSize: 12
                                        font.bold: true
                                    }
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "PH11=" + actuatorLimitStatus.extendedRaw
                                        color: actuatorLimitStatus.extendedActive ? "white" : Theme.textMuted
                                        font.pixelSize: 11
                                    }
                                }
                            }

                            Rectangle {
                                width: (parent.width - 8) / 2; height: 44; radius: 8
                                color: actuatorLimitStatus.retractedActive ? "#2DCE89" : Theme.backgroundColor
                                border.color: actuatorLimitStatus.retractedActive ? "#2DCE89" : Theme.borderDark
                                Column {
                                    anchors.centerIn: parent
                                    spacing: 2
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "收缩到位"
                                        color: actuatorLimitStatus.retractedActive ? "white" : Theme.textMain
                                        font.pixelSize: 12
                                        font.bold: true
                                    }
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: "PH19=" + actuatorLimitStatus.retractedRaw
                                        color: actuatorLimitStatus.retractedActive ? "white" : Theme.textMuted
                                        font.pixelSize: 11
                                    }
                                }
                            }
                        }

                        Text {
                            width: parent.width
                            text: actuatorLimitStatus.ok ? "限位输入: 正常轮询 500ms" : "限位输入: 读取失败/未导出"
                            color: actuatorLimitStatus.ok ? Theme.textMuted : "#FF4D4D"
                            font.pixelSize: 11
                            horizontalAlignment: Text.AlignHCenter
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderDark }

                    // Save button
                    Rectangle {
                        Layout.fillWidth: true; height: 64; radius: 8
                        color: Theme.primaryColor; border.color: Theme.primaryColor; border.width: 1
                        Row { anchors.centerIn: parent; spacing: 8
                            Text { text: "💾"; font.pixelSize: 24; color: "white"; anchors.verticalCenter: parent.verticalCenter }
                            Text { text: "保存配置"; color: "white"; font.bold: true; font.pixelSize: 16; anchors.verticalCenter: parent.verticalCenter }
                        }
                        MouseArea { anchors.fill: parent; onClicked: appCore.saveCalibrationParams(params); onPressed: parent.scale = 0.97; onReleased: parent.scale = 1.0 }
                    }

                    Rectangle {
                        Layout.fillWidth: true; height: 56; radius: 8
                        color: "#FF9F43"; border.color: "#FF9F43"; border.width: 1
                        Text {
                            anchors.centerIn: parent
                            text: "下发软件限位"
                            color: "white"
                            font.bold: true
                            font.pixelSize: 15
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: softwareLimitConfirmDialog.open()
                            onPressed: parent.scale = 0.97
                            onReleased: parent.scale = 1.0
                        }
                    }

                    Row {
                        Layout.fillWidth: true
                        spacing: 10
                        Rectangle {
                            width: (parent.width - 10) / 2; height: 64; radius: 8
                            color: Theme.backgroundColor; border.color: Theme.borderDark; border.width: 1
                            Text { anchors.centerIn: parent; text: "重载配置"; color: Theme.textMain; font.bold: true; font.pixelSize: 16 }
                            MouseArea { anchors.fill: parent; onClicked: loadCalibrationParams(); onPressed: parent.scale = 0.97; onReleased: parent.scale = 1.0 }
                        }
                        Rectangle {
                            width: (parent.width - 10) / 2; height: 64; radius: 8
                            color: Theme.backgroundColor; border.color: Theme.borderDark; border.width: 1
                            Text { anchors.centerIn: parent; text: "恢复默认"; color: Theme.textMain; font.bold: true; font.pixelSize: 16 }
                            MouseArea { 
                                anchors.fill: parent 
                                onClicked: {
                                    appCore.resetDefaultCalibration()
                                    loadCalibrationParams()
                                }
                                onPressed: parent.scale = 0.97
                                onReleased: parent.scale = 1.0
                            }
                        }
                    }
                }
            }

        }
    }

    // INTERNAL COMPONENTS
    component ParamInput : Rectangle {
        property string label: ""
        property var value: ""
        property string unit: ""
        property bool allowSign: true
        signal edited(var newVal)

        Layout.fillWidth: true
        Layout.preferredHeight: 100
        color: Theme.panelColor
        radius: 12
        border.color: Theme.borderDark
        border.width: 1

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 4
            Text { 
                text: label
                color: Theme.textMuted
                font.pixelSize: 13
                font.weight: Font.Medium
            }
            Text { 
                text: value
                color: Theme.primaryColor
                font.bold: true
                font.pixelSize: 24
            }
            Rectangle {
                visible: unit !== ""
                Layout.preferredHeight: 22
                Layout.preferredWidth: contentText.width + 12
                color: Theme.backgroundColor
                radius: 4
                Text {
                    id: contentText
                    anchors.centerIn: parent
                    text: unit
                    color: Theme.textMuted
                    font.pixelSize: 11
                }
            }
            Item { Layout.fillHeight: true }
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onEntered: parent.border.color = Theme.primaryColor
            onExited: parent.border.color = Theme.borderDark
            onClicked: {
                keypad.targetLabel = label
                keypad.currentValue = value.toString()
                keypad.targetParam = calibrationPage
                keypad.allowSign = allowSign
                keypad.callback = edited
                keypad.open()
            }
        }
    }

    component CalibrationButton : Rectangle {
        property string text: ""
        property string icon: ""
        property color btnColor: "transparent"
        signal clicked()

        Layout.fillWidth: true
        Layout.preferredHeight: 48
        radius: 8
        color: btnColor === "transparent" ? Theme.backgroundColor : btnColor
        border.color: btnColor === "transparent" ? Theme.borderDark : btnColor
        border.width: 1

        Row {
            anchors.centerIn: parent
            spacing: 8
            Text { 
                text: icon
                font.pixelSize: 16
                color: (btnColor === "transparent" || btnColor === Theme.backgroundColor) ? Theme.primaryColor : "white"
                visible: icon !== "" 
                anchors.verticalCenter: parent.verticalCenter
            }
            Text { 
                text: text
                color: (btnColor === "transparent" || btnColor === Theme.backgroundColor) ? Theme.textMain : "white"
                font.bold: true
                font.pixelSize: 13
                anchors.verticalCenter: parent.verticalCenter
            }
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onClicked: parent.clicked()
            onPressed: parent.scale = 0.97
            onReleased: parent.scale = 1.0
            onEntered: if (btnColor === "transparent") parent.border.color = Theme.primaryColor
            onExited: if (btnColor === "transparent") parent.border.color = Theme.borderDark
        }
    }

    // NUMERIC KEYPAD POPUP
    Dialog {
        id: retractActuatorConfirmDialog
        modal: true
        closePolicy: Popup.NoAutoClose
        z: 2500
        x: (calibrationPage.width - width) / 2
        y: (calibrationPage.height - height) / 2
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
                text: "确认收回推杆"
                color: Theme.textMain
                font.pixelSize: 20
                font.bold: true
                Layout.fillWidth: true
            }
            Text {
                text: "确认后将先控制电机退到后退限位，再收缩推杆。"
                color: Theme.textMuted
                font.pixelSize: 15
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Button {
                    text: "取消"
                    Layout.fillWidth: true
                    onClicked: retractActuatorConfirmDialog.close()
                }
                Button {
                    text: "确认"
                    Layout.fillWidth: true
                    onClicked: {
                        retractActuatorConfirmDialog.close()
                        if (appCore) appCore.actuatorRetract()
                    }
                }
            }
        }
    }

    Dialog {
        id: softwareLimitConfirmDialog
        modal: true
        closePolicy: Popup.NoAutoClose
        z: 2500
        x: (calibrationPage.width - width) / 2
        y: (calibrationPage.height - height) / 2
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
                text: "确认下发软件限位"
                color: Theme.textMain
                font.pixelSize: 20
                font.bold: true
                Layout.fillWidth: true
            }
            Text {
                text: "将通过485写入驱动器 H0A.41/H0A.43，并设置 H0A.40=1 立即生效。下发前会停止并失能电机。"
                color: Theme.textMuted
                font.pixelSize: 14
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Text {
                text: "正向: " + params.softwarePositiveLimitPosition + "\n反向: " + params.softwareNegativeLimitPosition
                color: Theme.primaryColor
                font.pixelSize: 16
                font.bold: true
                Layout.fillWidth: true
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Button {
                    text: "取消"
                    Layout.fillWidth: true
                    onClicked: softwareLimitConfirmDialog.close()
                }
                Button {
                    text: "确认下发"
                    Layout.fillWidth: true
                    onClicked: {
                        softwareLimitConfirmDialog.close()
                        if (appCore) {
                            appCore.saveCalibrationParams(params)
                            appCore.applyDriveSoftwareLimits()
                        }
                    }
                }
            }
        }
    }

    Popup {
        id: keypad
        property string targetLabel: ""
        property string currentValue: ""
        property var targetParam: null
        property var callback: null
        property bool allowSign: true

        x: (calibrationPage.width - width) / 2
        y: (calibrationPage.height - height) / 2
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
            layer.enabled: true
            // Subtle shadow effect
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
                    onClicked: keypad.close()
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
                        if (keypad.callback && !isNaN(parsedValue)) keypad.callback(parsedValue)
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
}
