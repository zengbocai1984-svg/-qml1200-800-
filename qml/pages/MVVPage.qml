import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."
import "../components"

Item {
    id: page
    width: 1280 - Theme.sidebarWidth
    height: 800

    property int chartMode: 0
    property int selectedMode: 1
    property bool manualMode: false
    property double manualVolumeLiters: 3.0
    property double manualSpeedLps: 1.0
    property int manualCycleCount: 6
    property int mvvRepeatCount: 2
    property var measuredModeCounts: [0, 0, 0, 0]
    property int activeRunMode: 0
    property bool activeRunManual: false
    property string manualEditField: ""
    property var curveData: []
    property var mvvParams: ({ MVV: 30.0, PEF: 1.57, BPM: 30.0, VT: 1.0, totalTime: 12.0 })
    property double minX: 0
    property double maxX: 12
    property double minY: -14
    property double maxY: 14
    property bool isRunning: false
    property bool curveStartResetting: appCore ? appCore.curveStartResetInProgress : false
    property bool coverExtended: appCore ? appCore.actuatorCoverExtended : false
    property bool pendingNextPointRun: false
    property bool pendingNextPointResetStarted: false
    property double currentTime: appCore ? appCore.currentTime : 0
    property double displayTime: currentTime
    property double visualRunStartMs: 0
    property var measuredFlowData: []
    property int maxMeasuredFlowSamples: 3000
    property double lastMeasuredFlowSampleTime: -1
    property int resetSpeedRpm: appCore ? appCore.getVolumePositionSpeedRpm() : 200

    onCurrentTimeChanged: {
        displayTime = currentTime
        if (isRunning) {
            visualRunStartMs = Date.now() - currentTime * 1000
        }
        canvas.requestPaint()
    }

    function resetMeasuredFlowData() {
        measuredFlowData = []
        lastMeasuredFlowSampleTime = -1
        canvas.requestPaint()
    }

    function appendMeasuredFlowSample(sampleTime, flow) {
        if (!isRunning || chartMode !== 0)
            return
        if (sampleTime === undefined || isNaN(sampleTime))
            sampleTime = currentTime
        if (lastMeasuredFlowSampleTime >= 0 && Math.abs(sampleTime - lastMeasuredFlowSampleTime) < 0.005)
            return

        var nextData = measuredFlowData.slice()
        nextData.push({ "x": sampleTime, "y": flow })
        if (nextData.length > maxMeasuredFlowSamples)
            nextData = nextData.slice(nextData.length - maxMeasuredFlowSamples)
        measuredFlowData = nextData
        lastMeasuredFlowSampleTime = sampleTime
        canvas.requestPaint()
    }

    function updateCurveData() {
        if (!appCore)
            return
        var data = manualMode
                ? appCore.getManualMVVPreviewData(manualVolumeLiters, manualSpeedLps, manualCycleCount, chartMode)
                : appCore.getMVVPreviewData(selectedMode - 1, chartMode)
        if (!data || data.length === 0)
            return
        curveData = data
        mvvParams = manualMode
                ? appCore.getManualMVVCurveParams(manualVolumeLiters, manualSpeedLps, manualCycleCount)
                : appCore.getMVVCurveParams(selectedMode - 1)

        var vMinX = curveData[0].x
        var vMaxX = curveData[0].x
        var vMinY = curveData[0].y
        var vMaxY = curveData[0].y
        for (var i = 0; i < curveData.length; i++) {
            var pt = curveData[i]
            if (pt.x < vMinX) vMinX = pt.x
            if (pt.x > vMaxX) vMaxX = pt.x
            if (pt.y < vMinY) vMinY = pt.y
            if (pt.y > vMaxY) vMaxY = pt.y
        }

        if (isRunning && chartMode !== 1 && currentTime > vMaxX)
            vMaxX = currentTime

        var padX = Math.max((vMaxX - vMinX) * 0.08, 0.5)
        var padY = Math.max((vMaxY - vMinY) * 0.12, 0.5)
        if (chartMode === 1) {
            minX = Math.min(vMinX, 0) - padX
            maxX = Math.max(vMaxX, 0) + padX
        } else {
            minX = 0
            maxX = vMaxX + padX
        }
        minY = Math.min(vMinY, 0) - padY
        maxY = Math.max(vMaxY, 0) + padY
        canvas.requestPaint()
    }

    function startVisualCursor() {
        visualRunStartMs = Date.now() - currentTime * 1000
        displayTime = currentTime
        canvas.requestPaint()
    }

    function syncVisualCursor() {
        displayTime = currentTime
        canvas.requestPaint()
    }

    Timer {
        interval: 33
        running: page.isRunning && page.chartMode !== 1
        repeat: true
        onTriggered: {
            if (page.visualRunStartMs <= 0)
                page.visualRunStartMs = Date.now() - page.currentTime * 1000
            var t = (Date.now() - page.visualRunStartMs) / 1000.0
            if (t < page.currentTime)
                t = page.currentTime
            page.displayTime = Math.min(t, page.maxX)
            canvas.requestPaint()
        }
    }

    onChartModeChanged: updateCurveData()
    onSelectedModeChanged: {
        resetMeasuredFlowData()
        updateCurveData()
    }
    onManualModeChanged: {
        resetMeasuredFlowData()
        updateCurveData()
    }
    onManualVolumeLitersChanged: updateCurveData()
    onManualSpeedLpsChanged: updateCurveData()
    onManualCycleCountChanged: {
        if (appCore)
            appCore.setStandardMVVCycleCount(manualCycleCount)
        updateCurveData()
    }
    Component.onCompleted: updateCurveData()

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
        } else if (manualEditField === "speed") {
            manualSpeedLps = Math.max(0.1, Math.min(10.0, value))
        } else if (manualEditField === "cycles") {
            manualCycleCount = Math.max(1, Math.min(60, Math.round(value)))
        } else if (manualEditField === "measurements") {
            mvvRepeatCount = Math.max(1, Math.min(20, Math.round(value)))
            manualEditField = ""
            return
        }
        manualMode = true
        manualEditField = ""
    }

    function measuredCountForMode(mode) {
        var index = Math.max(0, Math.min(3, mode - 1))
        return measuredModeCounts[index] || 0
    }

    function setMeasuredCountForMode(mode, count) {
        var index = Math.max(0, Math.min(3, mode - 1))
        var nextCounts = measuredModeCounts.slice()
        nextCounts[index] = Math.max(0, Math.round(count))
        measuredModeCounts = nextCounts
    }

    function resetMeasuredCounts() {
        measuredModeCounts = [0, 0, 0, 0]
    }

    function hasIncompleteMeasurementModes() {
        for (var i = 1; i <= 4; i++) {
            if (measuredCountForMode(i) < mvvRepeatCount)
                return true
        }
        return false
    }

    function nextMeasurementMode() {
        if (!hasIncompleteMeasurementModes()) {
            resetMeasuredCounts()
            return 1
        }
        if (measuredCountForMode(selectedMode) < mvvRepeatCount)
            return selectedMode
        for (var offset = 1; offset <= 4; offset++) {
            var candidate = ((selectedMode - 1 + offset) % 4) + 1
            if (measuredCountForMode(candidate) < mvvRepeatCount)
                return candidate
        }
        return selectedMode
    }

    function recordCompletedMeasurement() {
        if (activeRunManual || activeRunMode < 1 || activeRunMode > 4)
            return
        if (currentTime < mvvParams.totalTime * 0.95)
            return
        setMeasuredCountForMode(activeRunMode, measuredCountForMode(activeRunMode) + 1)
    }

    function nextStandardMode() {
        return selectedMode >= 4 ? 1 : selectedMode + 1
    }

    function startCurrentMvvRun() {
        if (!appCore || isRunning || curveStartResetting)
            return false
        resetMeasuredFlowData()
        activeRunMode = page.manualMode ? 0 : page.selectedMode
        activeRunManual = page.manualMode
        isRunning = page.manualMode
                ? appCore.startManualMVV(page.manualVolumeLiters, page.manualSpeedLps, page.manualCycleCount)
                : appCore.startMotor(60, page.selectedMode)
        if (!isRunning) {
            activeRunMode = 0
            activeRunManual = false
            resetMeasuredFlowData()
            return false
        }
        startVisualCursor()
        return true
    }

    function selectNextPointAndRun() {
        if (!appCore || isRunning || curveStartResetting || pendingNextPointRun)
            return
        manualMode = false
        selectedMode = nextMeasurementMode()
        pendingNextPointRun = true
        pendingNextPointResetStarted = false
        appCore.requestSelectedCurveCalibration(60, page.selectedMode, page.resetSpeedRpm)
    }

    function runSelectedModeAfterReset() {
        if (!pendingNextPointRun || curveStartResetting || isRunning)
            return
        pendingNextPointRun = false
        pendingNextPointResetStarted = false
        startCurrentMvvRun()
    }

    Timer {
        id: nextPointRunDelay
        interval: 120
        repeat: false
        onTriggered: page.runSelectedModeAfterReset()
    }

    Connections {
        target: appCore
        function onSimulationFinished() {
            if (isRunning)
                page.recordCompletedMeasurement()
            isRunning = false
            activeRunMode = 0
            activeRunManual = false
            syncVisualCursor()
        }
        function onMeasuredFlowSampled(sampleTime, flow) {
            page.appendMeasuredFlowSample(sampleTime, flow)
        }
        function onCurveStartResetInProgressChanged(inProgress) {
            if (inProgress && page.pendingNextPointRun) {
                page.pendingNextPointResetStarted = true
            } else if (!inProgress && page.pendingNextPointRun && page.pendingNextPointResetStarted) {
                nextPointRunDelay.restart()
            }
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
            Layout.preferredHeight: 50
            spacing: 18

            Text {
                text: "MVV 测量模式"
                font.pixelSize: Theme.fontSizeTitle
                font.family: Theme.fontFamily
                font.bold: true
                color: Theme.textMain
            }

            Text {
                text: (page.manualMode ? "手动 " : "") + page.mvvParams.MVV.toFixed(0) + " L/min 正弦波"
                font.pixelSize: 24
                font.family: Theme.fontFamily
                color: Theme.primaryColor
            }

            Item { Layout.fillWidth: true }

            RowLayout {
                spacing: 4
                Repeater {
                    model: ["流速 - 时间", "流速 - 容积", "容积 - 时间"]
                    Rectangle {
                        Layout.preferredWidth: 132
                        Layout.preferredHeight: 32
                        radius: 16
                        color: page.chartMode === index ? Theme.primaryColor : "transparent"
                        border.color: page.chartMode === index ? Theme.primaryColor : Theme.borderDark
                        border.width: 1

                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: page.chartMode === index ? "white" : Theme.textMuted
                            font.pixelSize: 20
                            font.bold: page.chartMode === index
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: page.chartMode = index
                        }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 58
            color: Theme.panelColor
            radius: Theme.defaultRadius
            border.color: Theme.borderDark

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 14
                spacing: 12

                RowLayout {
                    spacing: 4
                    Repeater {
                        model: [
                            { mode: 1, label: "30" },
                            { mode: 2, label: "50" },
                            { mode: 3, label: "60" },
                            { mode: 4, label: "100" }
                        ]
                        Rectangle {
                            Layout.preferredWidth: 80
                            Layout.preferredHeight: 46
                            radius: 10
                            color: !page.manualMode && page.selectedMode === modelData.mode ? Theme.primaryColor : "transparent"
                            border.color: !page.manualMode && page.selectedMode === modelData.mode ? Theme.primaryColor : Theme.borderDark
                            border.width: 1

                            Column {
                                anchors.centerIn: parent
                                spacing: 1
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: modelData.label
                                    color: !page.manualMode && page.selectedMode === modelData.mode ? "white" : Theme.textMuted
                                    font.pixelSize: 16
                                    font.bold: !page.manualMode && page.selectedMode === modelData.mode
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "已测 " + page.measuredCountForMode(modelData.mode) + "/" + page.mvvRepeatCount
                                    color: !page.manualMode && page.selectedMode === modelData.mode ? "white" : Theme.textMuted
                                    font.pixelSize: 13
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                enabled: !page.isRunning && !page.curveStartResetting
                                onClicked: {
                                    page.manualMode = false
                                    page.selectedMode = modelData.mode
                                }
                            }
                        }
                    }
                }

                Rectangle {
                    Layout.preferredWidth: 74
                    Layout.preferredHeight: 32
                    radius: 16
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
                        enabled: !page.isRunning && !page.curveStartResetting
                        onClicked: page.manualMode = true
                    }
                }

                Item { Layout.fillWidth: true }

                RowLayout {
                    spacing: 8
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter

                    Repeater {
                        model: [
                            { field: "volume", label: "容量", value: page.manualVolumeLiters.toFixed(2), unit: "L" },
                            { field: "speed", label: "速度", value: page.manualSpeedLps.toFixed(2), unit: "L/s" },
                            { field: "cycles", label: "周期", value: page.manualCycleCount.toString(), unit: "周期" },
                            { field: "measurements", label: "测量次数", value: page.mvvRepeatCount.toString(), displayValue: page.mvvRepeatCount + "次", unit: "" }
                        ]

                        RowLayout {
                            spacing: modelData.field === "measurements" ? 2 : 4
                            Text {
                                text: modelData.label
                                color: Theme.textMuted
                                font.pixelSize: modelData.field === "measurements" ? 14 : 15
                            }
                            Rectangle {
                                Layout.preferredWidth: modelData.field === "measurements" ? 58 : 64
                                Layout.preferredHeight: 34
                                radius: 6
                                color: Theme.backgroundColor
                                border.color: page.manualMode ? Theme.primaryColor : Theme.borderDark
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.displayValue ? modelData.displayValue : modelData.value
                                    color: Theme.textMain
                                    font.pixelSize: 17
                                    font.bold: true
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    enabled: !page.isRunning && !page.curveStartResetting
                                    onClicked: page.openManualKeypad(modelData.field, modelData.label, modelData.value)
                                }
                            }
                            Text {
                                visible: !!modelData.unit
                                text: modelData.unit
                                color: Theme.textMuted
                                font.pixelSize: 14
                            }
                        }
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 24

            Item {
                id: chartPanel
                Layout.fillWidth: true
                Layout.fillHeight: true

                Rectangle {
                    anchors.fill: parent
                    color: Theme.panelColor
                    radius: Theme.defaultRadius
                    border.color: Theme.borderDark

                    Item {
                        anchors.fill: parent
                        anchors.margins: 20

                        Canvas {
                            id: canvas
                            anchors.fill: parent
                            onPaint: {
                                var ctx = getContext("2d")
                                ctx.clearRect(0, 0, width, height)
                                if (!curveData || curveData.length < 2)
                                    return

                                var rangeX = maxX - minX || 1
                                var rangeY = maxY - minY || 1

                                function getNiceStep(range, ticks) {
                                    var roughStep = range / ticks
                                    var power = Math.floor(Math.log(roughStep) / Math.LN10)
                                    var norm = roughStep / Math.pow(10, power)
                                    var snap = (norm <= 1.5) ? 1 : (norm <= 3 ? 2 : (norm <= 7 ? 5 : 10))
                                    return snap * Math.pow(10, power)
                                }

                                var stepX = getNiceStep(rangeX, 10)
                                var stepY = getNiceStep(rangeY, 10)
                                var startTickX = Math.ceil(minX / stepX) * stepX
                                var startTickY = Math.ceil(minY / stepY) * stepY
                                var originX = (0 - minX) * width / rangeX
                                var originY = (maxY - 0) * height / rangeY
                                var drawOrigX = originX >= 0 && originX <= width ? originX : 20
                                var drawOrigY = originY >= 0 && originY <= height ? originY : height - 20

                                ctx.beginPath()
                                ctx.strokeStyle = "#4D4DFF"
                                ctx.globalAlpha = 0.45
                                if (typeof ctx.setLineDash === "function")
                                    ctx.setLineDash([2, 4])
                                ctx.lineWidth = 1
                                for (var tx = startTickX; tx <= maxX; tx += stepX) {
                                    var pxTick = (tx - minX) * width / rangeX
                                    ctx.moveTo(pxTick, 0)
                                    ctx.lineTo(pxTick, height)
                                }
                                for (var ty = startTickY; ty <= maxY; ty += stepY) {
                                    var pyTick = (maxY - ty) * height / rangeY
                                    ctx.moveTo(0, pyTick)
                                    ctx.lineTo(width, pyTick)
                                }
                                ctx.stroke()
                                ctx.globalAlpha = 1
                                if (typeof ctx.setLineDash === "function")
                                    ctx.setLineDash([])

                                ctx.beginPath()
                                ctx.strokeStyle = Theme.textMuted
                                ctx.lineWidth = 1.5
                                ctx.moveTo(0, drawOrigY)
                                ctx.lineTo(width, drawOrigY)
                                if (originX >= 0 && originX <= width) {
                                    ctx.moveTo(originX, 0)
                                    ctx.lineTo(originX, height)
                                }
                                ctx.stroke()

                                ctx.font = "12px sans-serif"
                                ctx.fillStyle = Theme.textMain
                                ctx.strokeStyle = Theme.textMain
                                ctx.textAlign = "center"
                                ctx.textBaseline = "top"
                                for (var tx2 = startTickX; tx2 <= maxX; tx2 += stepX) {
                                    var pxTick2 = (tx2 - minX) * width / rangeX
                                    if (Math.abs(tx2) > 0.001)
                                        ctx.fillText(Number(tx2.toFixed(2)).toString(), pxTick2, drawOrigY + 8)
                                }
                                ctx.textAlign = "right"
                                ctx.textBaseline = "middle"
                                for (var ty2 = startTickY; ty2 <= maxY; ty2 += stepY) {
                                    var pyTick2 = (maxY - ty2) * height / rangeY
                                    if (Math.abs(ty2) > 0.001)
                                        ctx.fillText(Number(ty2.toFixed(2)).toString(), drawOrigX - 8, pyTick2)
                                    else
                                        ctx.fillText("0", drawOrigX - 8, drawOrigY + 12)
                                }

                                ctx.strokeStyle = Theme.primaryColor
                                ctx.lineWidth = 1.8
                                ctx.beginPath()
                                for (var i = 0; i < curveData.length; i++) {
                                    var pt = curveData[i]
                                    var px = (pt.x - minX) * width / rangeX
                                    var py = (maxY - pt.y) * height / rangeY
                                    if (i === 0) ctx.moveTo(px, py)
                                    else ctx.lineTo(px, py)
                                }
                                ctx.stroke()

                                if (page.chartMode === 0 && page.measuredFlowData && page.measuredFlowData.length >= 2) {
                                    ctx.beginPath()
                                    ctx.strokeStyle = "#00C853"
                                    ctx.lineWidth = 2.5
                                    ctx.lineCap = "round"
                                    ctx.lineJoin = "round"
                                    for (var mi = 0; mi < page.measuredFlowData.length; mi++) {
                                        var mp = page.measuredFlowData[mi]
                                        var mx = (mp.x - minX) * width / rangeX
                                        var my = (maxY - mp.y) * height / rangeY
                                        if (mi === 0) ctx.moveTo(mx, my)
                                        else ctx.lineTo(mx, my)
                                    }
                                    ctx.stroke()
                                }
                            }
                        }
                    }

                    PefCorrectionControl {
                        anchors.fill: parent
                        standardPef: page.mvvParams.PEF
                        curveType: 60
                        curveParam: page.selectedMode
                    }
                }
            }

            Rectangle {
                id: controlsPanel
                Layout.fillWidth: true
                Layout.preferredHeight: 96
                color: Theme.panelColor
                radius: Theme.defaultRadius
                border.color: Theme.borderDark

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12

                    RowLayout {
                        id: metricsRow
                        spacing: 30
                        Layout.alignment: Qt.AlignVCenter

                        Repeater {
                            model: [
                                { label: "MVV", value: page.mvvParams.MVV.toFixed(0), unit: "L/min" },
                                { label: "峰值流量", value: page.mvvParams.PEF.toFixed(2), unit: "L/s" },
                                { label: "频率", value: page.mvvParams.BPM.toFixed(0), unit: "次/min" },
                                { label: "潮气量", value: page.mvvParams.VT.toFixed(2), unit: "L" }
                            ]
                            ColumnLayout {
                                spacing: 6
                                Layout.preferredWidth: 98
                                Text {
                                    text: modelData.label
                                    color: Theme.textMuted
                                    font.pixelSize: 15
                                    Layout.alignment: Qt.AlignHCenter
                                }
                                Text {
                                    text: modelData.value
                                    color: Theme.textMain
                                    font.pixelSize: 24
                                    font.bold: true
                                    Layout.alignment: Qt.AlignHCenter
                                }
                                Text {
                                    text: modelData.unit
                                    color: Theme.textMuted
                                    font.pixelSize: 13
                                    Layout.alignment: Qt.AlignHCenter
                                }
                            }
                        }
                    }

                    Item { Layout.fillWidth: true }

                    RowLayout {
                        id: actionsRow
                        spacing: 12
                        Layout.alignment: Qt.AlignVCenter

                        Rectangle {
                            Layout.preferredWidth: 124
                            Layout.preferredHeight: 58
                            radius: height / 2
                            color: isRunning ? Theme.accentGreen : (curveStartResetting ? "#F59E0B" : Theme.primaryColor)
                            opacity: startMouseArea.pressed ? 0.85 : 1.0
                            MouseArea {
                                id: startMouseArea
                                anchors.fill: parent
                                enabled: !isRunning && !curveStartResetting
                                onClicked: page.startCurrentMvvRun()
                            }
                            Text {
                                anchors.centerIn: parent
                                text: curveStartResetting ? "复位中" : (isRunning ? "运行中" : "开始")
                                color: isRunning ? Theme.textDark : "white"
                                font.bold: true
                                font.pixelSize: 18
                            }
                        }

                        Rectangle {
                            Layout.preferredWidth: 124
                            Layout.preferredHeight: 58
                            radius: height / 2
                            color: nextPointMouseArea.pressed ? Qt.rgba(10, 132, 255, 0.12) : "transparent"
                            border.color: Theme.primaryColor
                            border.width: 1.5
                            opacity: (!isRunning && !curveStartResetting && !pendingNextPointRun) ? 1.0 : 0.45
                            MouseArea {
                                id: nextPointMouseArea
                                anchors.fill: parent
                                enabled: !isRunning && !curveStartResetting && !pendingNextPointRun
                                onClicked: page.selectNextPointAndRun()
                            }
                            Text {
                                anchors.centerIn: parent
                                text: page.pendingNextPointRun ? "复位中" : "下一点"
                                color: Theme.primaryColor
                                font.bold: true
                                font.pixelSize: 18
                            }
                        }

                        Rectangle {
                            Layout.preferredWidth: 124
                            Layout.preferredHeight: 58
                            radius: height / 2
                            color: stopMouseArea.pressed ? Qt.rgba(1, 1, 1, 0.05) : "transparent"
                            border.color: isRunning ? "#FF4D4F" : Theme.textMuted
                            border.width: 1.5
                            MouseArea {
                                id: stopMouseArea
                                anchors.fill: parent
                                onClicked: {
                                    pendingNextPointRun = false
                                    pendingNextPointResetStarted = false
                                    if (appCore)
                                        appCore.stopMotor()
                                    isRunning = false
                                }
                            }
                            Text {
                                anchors.centerIn: parent
                                text: "停止"
                                color: isRunning ? "#FF4D4F" : Theme.textMuted
                                font.bold: true
                                font.pixelSize: 18
                            }
                        }

                        Rectangle {
                            Layout.preferredWidth: 124
                            Layout.preferredHeight: 58
                            radius: height / 2
                            color: resetMouseArea.pressed ? Qt.rgba(1, 1, 1, 0.05) : "transparent"
                            border.color: Theme.textMuted
                            border.width: 1.5
                            MouseArea {
                                id: resetMouseArea
                                anchors.fill: parent
                                enabled: !curveStartResetting
                                onClicked: {
                                    isRunning = false
                                    pendingNextPointRun = false
                                    pendingNextPointResetStarted = false
                                    if (appCore) {
                                        if (page.manualMode)
                                            appCore.requestManualMVVCalibration(page.manualVolumeLiters, page.manualSpeedLps, page.manualCycleCount, page.resetSpeedRpm)
                                        else
                                            appCore.requestSelectedCurveCalibration(60, page.selectedMode, page.resetSpeedRpm)
                                    }
                                }
                            }
                            Text {
                                anchors.centerIn: parent
                                text: curveStartResetting ? "复位中" : "复位"
                                color: Theme.textMuted
                                font.bold: true
                                font.pixelSize: 18
                            }
                        }

                        Rectangle {
                            Layout.preferredWidth: 170
                            Layout.preferredHeight: 58
                            radius: height / 2
                            color: (isRunning || curveStartResetting) ? Theme.textMuted : (coverExtended ? "#7B61FF" : "#3498DB")
                            opacity: (isRunning || curveStartResetting) ? 0.45 : (coverMouseArea.pressed ? 0.85 : 1.0)
                            MouseArea {
                                id: coverMouseArea
                                anchors.fill: parent
                                enabled: !isRunning && !curveStartResetting
                                onClicked: {
                                    if (appCore) {
                                        if (coverExtended) retractActuatorConfirmDialog.open()
                                        else appCore.actuatorExtend()
                                    }
                                }
                            }
                            Text {
                                anchors.centerIn: parent
                                text: (isRunning || curveStartResetting) ? "运行中禁用" : (coverExtended ? "收回保护罩" : "伸出保护罩")
                                color: "white"
                                font.bold: true
                                font.pixelSize: 16
                            }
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

    NumericKeypadPopup {
        id: manualKeypad
        onAccepted: page.applyManualKeypadValue(value)
        onCancelled: page.manualEditField = ""
    }
}
