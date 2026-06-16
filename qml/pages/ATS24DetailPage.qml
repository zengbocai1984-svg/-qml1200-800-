import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."
import "../components"

Item {
    id: detailPage
    width: 1280 - Theme.sidebarWidth
    height: 800

    property int waveIndex: 0
    property string waveTitle: "CURVE " + (waveIndex < 9 ? "0"+(waveIndex+1) : (waveIndex+1))
    property int chartMode: 0 // 0: Flow-Time, 1: Flow-Volume, 2: Volume-Time, 3: Volume Calibration
    property double calibrationVolume: 1.0
    property double cylinderDiameter: 200.0
    property int calibrationSpeedRpm: 200
    property double screwLeadMm: 25.0
    property double totalReductionRatio: 3.99
    property double positionPulsesPerMotorRev: 10000.0
    property double encoderUnitsPerMm: 653.8816
    property var calibrationPoints: [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0]

    property var curveData: []
    property var curveParams: ({FVC: 0, FEV1: 0, PEF: 0, FEF2575: 0})
    property double minX: 0
    property double maxX: 10
    property double minY: -5
    property double maxY: 10
    property bool isRunning: false
    property bool curveStartResetting: appCore ? appCore.curveStartResetInProgress : false
    property bool coverExtended: appCore ? appCore.actuatorCoverExtended : false
    property double currentTime: appCore ? appCore.currentTime : 0
    property double displayTime: currentTime
    property double visualRunStartMs: 0
    property Item calibrationKeyboardTarget: null
    property bool calibrationSpeedLoaded: false
    property var measuredFlowData: []
    property int maxMeasuredFlowSamples: 3000
    property double lastMeasuredFlowSampleTime: -1
    property string volumeResetPromptMessage: ""

    onCalibrationSpeedRpmChanged: {
        if (calibrationSpeedLoaded && appCore) {
            appCore.saveVolumePositionSpeedRpm(calibrationSpeedRpm)
        }
    }

    function openCalibrationKeyboard(target) {
        calibrationKeyboardTarget = target
        calibrationKeyboard.targetLabel = "修正系数"
        calibrationKeyboard.currentValue = target.text
        calibrationKeyboard.allowSign = false
        calibrationKeyboard.open()
    }

    function commitCalibrationInput(value) {
        if (calibrationKeyboardTarget && calibrationKeyboardTarget.commitCorrectionFactor)
            calibrationKeyboardTarget.commitCorrectionFactor(value)
        closeCalibrationKeyboard()
    }

    function closeCalibrationKeyboard() {
        if (calibrationKeyboardTarget) {
            calibrationKeyboardTarget.focus = false
        }
        calibrationKeyboardTarget = null
    }

    onCurrentTimeChanged: {
        displayTime = currentTime;
        if (isRunning) {
            visualRunStartMs = Date.now() - currentTime * 1000;
        }
        canvas.requestPaint();
    }

    Timer {
        interval: 33
        running: detailPage.isRunning && detailPage.chartMode !== 1 && detailPage.chartMode !== 3
        repeat: true
        onTriggered: {
            if (detailPage.visualRunStartMs <= 0) {
                detailPage.visualRunStartMs = Date.now() - detailPage.currentTime * 1000;
            }
            var t = (Date.now() - detailPage.visualRunStartMs) / 1000.0;
            if (t < detailPage.currentTime) {
                t = detailPage.currentTime;
            }
            detailPage.displayTime = Math.min(t, detailPage.maxX);
            canvas.requestPaint();
        }
    }

    function startVisualCursor() {
        visualRunStartMs = Date.now() - currentTime * 1000;
        displayTime = currentTime;
        canvas.requestPaint();
    }

    function syncVisualCursor() {
        displayTime = currentTime;
        canvas.requestPaint();
    }

    function resetMeasuredFlowData() {
        measuredFlowData = [];
        lastMeasuredFlowSampleTime = -1;
        canvas.requestPaint();
    }

    function appendMeasuredFlowSample(sampleTime, flow) {
        if (!isRunning || chartMode !== 0)
            return;
        if (sampleTime === undefined || isNaN(sampleTime))
            sampleTime = currentTime;
        if (lastMeasuredFlowSampleTime >= 0 && Math.abs(sampleTime - lastMeasuredFlowSampleTime) < 0.005)
            return;

        var nextData = measuredFlowData.slice();
        nextData.push({ "x": sampleTime, "y": flow });
        if (nextData.length > maxMeasuredFlowSamples) {
            nextData = nextData.slice(nextData.length - maxMeasuredFlowSamples);
        }
        measuredFlowData = nextData;
        lastMeasuredFlowSampleTime = sampleTime;
        canvas.requestPaint();
    }

    function updateCurveData() {
        if (!appCore) return;
        var data = appCore.getATS24PreviewData(waveIndex, chartMode);
        if (!data || data.length === 0) return;
        curveData = data;
        curveParams = appCore.getATS24CurveParams(waveIndex);
        
        var vMinX = 0, vMaxX = 0;
        var vMinY = 0, vMaxY = 0;
        
        if (curveData.length > 0) {
            vMinX = curveData[0].x; vMaxX = curveData[0].x;
            vMinY = curveData[0].y; vMaxY = curveData[0].y;
        }

        for (var i = 0; i < curveData.length; i++) {
            var pt = curveData[i];
            if (pt.x < vMinX) vMinX = pt.x;
            if (pt.x > vMaxX) vMaxX = pt.x;
            if (pt.y < vMinY) vMinY = pt.y;
            if (pt.y > vMaxY) vMaxY = pt.y;
        }
        
        if (isRunning && chartMode !== 1 && currentTime > vMaxX) vMaxX = currentTime;

        var padX = Math.max((vMaxX - vMinX) * 0.1, 0.5);
        var padY = Math.max((vMaxY - vMinY) * 0.1, 0.5);
        
        if (chartMode === 1) { // Flow-Volume
            var maxAbsX = Math.max(Math.abs(vMinX), Math.abs(vMaxX));
            if (maxAbsX < 0.1) maxAbsX = 5.0; // fallback
            minX = -maxAbsX - padX;
            maxX = maxAbsX + padX;
            
            minY = Math.min(vMinY, 0) - padY;
            maxY = Math.max(vMaxY, 0) + padY;
        } else {
            minX = 0;
            maxX = vMaxX + padX;
            minY = Math.min(vMinY, 0) - padY;
            maxY = Math.max(vMaxY, 0) + padY;
        }
        
        canvas.requestPaint();
    }

    onChartModeChanged: updateCurveData()
    Component.onCompleted: {
        if (appCore) {
            calibrationSpeedRpm = appCore.getVolumePositionSpeedRpm()
        }
        calibrationSpeedLoaded = true
        updateCurveData()
    }

    Connections {
        target: appCore
        function onSimulationFinished() {
            isRunning = false
            syncVisualCursor()
        }
        function onMeasuredFlowSampled(sampleTime, flow) {
            detailPage.appendMeasuredFlowSample(sampleTime, flow)
        }
        function onVolumeResetPromptRequested(message) {
            if (detailPage.chartMode !== 3)
                return
            isRunning = false
            detailPage.volumeResetPromptMessage = message
            volumeResetPromptDialog.open()
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Theme.backgroundColor
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 20

        // HEADER
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 50
            spacing: 20

            // BACK BUTTON
            Rectangle {
                width: 48
                height: 48
                radius: 24
                color: Theme.panelColor
                border.color: Theme.borderDark
                
                Text {
                    anchors.centerIn: parent
                    text: "◀"
                    color: Theme.textMuted
                    font.pixelSize: 20
                }
                
                MouseArea {
                    anchors.fill: parent
                    onClicked: {
                        detailPage.StackView.view.pop()
                    }
                }
            }

            Text {
                text: "ATS-24 面板"
                font.pixelSize: Theme.fontSizeTitle
                font.family: Theme.fontFamily
                font.bold: true
                color: Theme.textMain
            }

            Rectangle {
                Layout.preferredWidth: 2
                Layout.preferredHeight: 24
                color: Theme.borderDark
            }

            Text {
                text: detailPage.waveTitle
                font.pixelSize: Theme.fontSizeTitle
                font.family: Theme.fontFamily
                // font.bold: true
                color: Theme.primaryColor
            }

            Item { Layout.fillWidth: true } // spacer

            // MODE SELECTOR
            RowLayout {
                spacing: 4
                
                Repeater {
                    model: ["流速 - 时间", "流速 - 容积", "容积 - 时间", "容积"]
                    Rectangle {
                        Layout.preferredWidth: 150
                        Layout.preferredHeight: 32
                        radius: 16
                        color: detailPage.chartMode === index ? Theme.primaryColor : "transparent"
                        border.color: detailPage.chartMode === index ? Theme.primaryColor : Theme.borderDark
                        border.width: 1

                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: detailPage.chartMode === index ? "white" : Theme.textMuted
                            font.pixelSize: 20
                            font.bold: detailPage.chartMode === index
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: detailPage.chartMode = index
                        }
                    }
                }
            }
        }

        // MAIN CONTENT (Chart top, Controls bottom)
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 24

            // TOP: CHART / CALIBRATION AREA
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                Rectangle {
                    anchors.fill: parent
                    visible: detailPage.chartMode !== 3
                    color: Theme.panelColor
                    radius: Theme.defaultRadius
                    border.color: Theme.borderDark

                    ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: {
                                if (detailPage.chartMode === 0) return "流速 (L/s) vs 时间 (s)"
                                if (detailPage.chartMode === 1) return "流速 (L/s) vs 容积 (L)"
                                return "容积 (L) vs 时间 (s)"
                            }
                            color: Theme.textMuted
                            font.pixelSize: 14
                        }
                        Item { Layout.fillWidth: true }
                    }

                    // Large Chart Placeholder
                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        
                        // Real Curve Drawing
                        Canvas {
                            id: canvas
                            anchors.fill: parent
                            onPaint: {
                                var ctx = getContext("2d");
                                ctx.clearRect(0, 0, width, height);
                                if (!curveData || curveData.length < 2) return;

                                var rangeX = maxX - minX || 1;
                                var rangeY = maxY - minY || 1;

                                function getNiceStep(range, ticks) {
                                    var roughStep = range / ticks;
                                    var power = Math.floor(Math.log(roughStep) / Math.LN10);
                                    var norm = roughStep / Math.pow(10, power);
                                    var snap = (norm <= 1.5) ? 1 : (norm <= 3 ? 2 : (norm <= 7 ? 5 : 10));
                                    return snap * Math.pow(10, power);
                                }

                                var stepX = getNiceStep(rangeX, 10);
                                var stepY = getNiceStep(rangeY, 10);

                                var startTickX = Math.ceil(minX / stepX) * stepX;
                                var startTickY = Math.ceil(minY / stepY) * stepY;

                                var originX = (0 - minX) * width / rangeX;
                                var originY = (maxY - 0) * height / rangeY;

                                // 1. Draw grid
                                ctx.beginPath();
                                ctx.strokeStyle = "#4D4DFF";
                                ctx.globalAlpha = 0.5;
                                var hasLineDash = (typeof ctx.setLineDash === "function");
                                if (hasLineDash) ctx.setLineDash([2, 4]);
                                ctx.lineWidth = 1;
                                
                                for (var tx = startTickX; tx <= maxX; tx += stepX) {
                                    var pxTick = (tx - minX) * width / rangeX;
                                    ctx.moveTo(pxTick, 0);
                                    ctx.lineTo(pxTick, height);
                                }
                                for (var ty = startTickY; ty <= maxY; ty += stepY) {
                                    var pyTick = (maxY - ty) * height / rangeY;
                                    ctx.moveTo(0, pyTick);
                                    ctx.lineTo(width, pyTick);
                                }
                                ctx.stroke();
                                if (hasLineDash) ctx.setLineDash([]);
                                ctx.globalAlpha = 1.0;

                                // 2. Draw Axes
                                ctx.beginPath();
                                ctx.strokeStyle = Theme.textMain;
                                ctx.lineWidth = 1;
                                var drawOrigY = originY >= 0 && originY <= height ? originY : (height - 20);
                                var drawOrigX = originX >= 0 && originX <= width ? originX : 20;
                                
                                if (originY >= 0 && originY <= height) {
                                    ctx.moveTo(0, originY);
                                    ctx.lineTo(width, originY);
                                }
                                if (originX >= 0 && originX <= width) {
                                    ctx.moveTo(originX, 0);
                                    ctx.lineTo(originX, height);
                                }
                                ctx.stroke();

                                // 3. Draw Ticks and Labels
                                ctx.font = "12px sans-serif";
                                ctx.fillStyle = Theme.textMain;
                                ctx.strokeStyle = Theme.textMain;
                                ctx.beginPath();
                                
                                ctx.textAlign = "center";
                                ctx.textBaseline = "top";
                                for (var tx2 = startTickX; tx2 <= maxX; tx2 += stepX) {
                                    var pxTick2 = (tx2 - minX) * width / rangeX;
                                    ctx.moveTo(pxTick2, drawOrigY - 4);
                                    ctx.lineTo(pxTick2, drawOrigY + 4);
                                    if (Math.abs(tx2) > 0.001) {
                                        ctx.fillText(Number(tx2.toFixed(2)).toString(), pxTick2, drawOrigY + 8);
                                    }
                                }
                                
                                ctx.textAlign = "right";
                                ctx.textBaseline = "middle";
                                for (var ty2 = startTickY; ty2 <= maxY; ty2 += stepY) {
                                    var pyTick2 = (maxY - ty2) * height / rangeY;
                                    ctx.moveTo(drawOrigX - 4, pyTick2);
                                    ctx.lineTo(drawOrigX + 4, pyTick2);
                                    if (Math.abs(ty2) > 0.001) {
                                        ctx.fillText(Number(ty2.toFixed(2)).toString(), drawOrigX - 8, pyTick2);
                                    } else {
                                        ctx.fillText("0", drawOrigX - 8, drawOrigY + 12);
                                    }
                                }
                                ctx.stroke();

                                // 4. Draw the Curve
                                ctx.strokeStyle = Theme.primaryColor;
                                ctx.lineWidth = 1.5;
                                ctx.beginPath();

                                for (var i = 0; i < curveData.length; i++) {
                                    var pt = curveData[i];
                                    var px = (pt.x - minX) * width / rangeX;
                                    var py = (maxY - pt.y) * height / rangeY;
                                    
                                    if (i === 0) ctx.moveTo(px, py);
                                    else ctx.lineTo(px, py);
                                }
                                ctx.stroke();

                                function drawMeasuredFlowCurve() {
                                    if (detailPage.chartMode !== 0 || !detailPage.measuredFlowData || detailPage.measuredFlowData.length < 2)
                                        return;

                                    ctx.beginPath();
                                    ctx.strokeStyle = "#00C853";
                                    ctx.lineWidth = 2.5;
                                    ctx.lineCap = "round";
                                    ctx.lineJoin = "round";

                                    function measuredToCanvas(pt) {
                                        return {
                                            "x": (pt.x - minX) * width / rangeX,
                                            "y": (maxY - pt.y) * height / rangeY
                                        };
                                    }

                                    var firstMeasured = measuredToCanvas(detailPage.measuredFlowData[0]);
                                    ctx.moveTo(firstMeasured.x, firstMeasured.y);
                                    for (var mi = 1; mi < detailPage.measuredFlowData.length; mi++) {
                                        var measuredPt = measuredToCanvas(detailPage.measuredFlowData[mi]);
                                        if (mi < detailPage.measuredFlowData.length - 1) {
                                            var nextMeasuredPt = measuredToCanvas(detailPage.measuredFlowData[mi + 1]);
                                            ctx.quadraticCurveTo(measuredPt.x, measuredPt.y,
                                                                 (measuredPt.x + nextMeasuredPt.x) / 2,
                                                                 (measuredPt.y + nextMeasuredPt.y) / 2);
                                        } else {
                                            ctx.lineTo(measuredPt.x, measuredPt.y);
                                        }
                                    }
                                    var lastMeasuredData = detailPage.measuredFlowData[detailPage.measuredFlowData.length - 1];
                                    if (detailPage.isRunning && detailPage.displayTime > lastMeasuredData.x) {
                                        var followX = (Math.min(detailPage.displayTime, maxX) - minX) * width / rangeX;
                                        var lastMeasuredCanvas = measuredToCanvas(lastMeasuredData);
                                        ctx.lineTo(followX, lastMeasuredCanvas.y);
                                    }
                                    ctx.stroke();
                                }

                                drawMeasuredFlowCurve();
                            }
                        }
                    }
                }

                    PefCorrectionControl {
                        anchors.fill: parent
                        standardPef: detailPage.curveParams.PEF
                        curveType: 24
                        curveParam: detailPage.waveIndex + 1
                    }
                }

                // VOLUME CALIBRATION UI
                Rectangle {
                    anchors.fill: parent
                    visible: detailPage.chartMode === 3
                    color: Theme.panelColor
                    radius: Theme.defaultRadius
                    border.color: Theme.borderDark
                    
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 12

                        RowLayout {
                            id: volumeParameterRow
                            spacing: 16
                            Layout.alignment: Qt.AlignHCenter
                            Layout.preferredHeight: 52
                            Layout.minimumHeight: 52
                            Layout.topMargin: 4
                            Layout.bottomMargin: 2
                            Text {
                                text: "缸径 (mm):"
                                color: Theme.textMain
                                font.pixelSize: 20
                                font.bold: true
                            }
                            TextField {
                                id: cylinderDiameterInput
                                text: detailPage.cylinderDiameter.toString()
                                font.pixelSize: 20
                                color: Theme.textMain
                                background: Rectangle {
                                    color: "transparent"
                                    border.color: Theme.borderDark
                                    border.width: 1
                                    radius: 4
                                }
                                Layout.preferredWidth: 120
                                Layout.preferredHeight: 42
                                Layout.minimumHeight: 42
                                horizontalAlignment: TextInput.AlignHCenter
                                selectByMouse: true
                                inputMethodHints: Qt.ImhFormattedNumbersOnly
                                onActiveFocusChanged: {
                                    if (activeFocus) {
                                        detailPage.openCalibrationKeyboard(cylinderDiameterInput)
                                    }
                                }
                                TapHandler {
                                    onTapped: detailPage.openCalibrationKeyboard(cylinderDiameterInput)
                                }
                                onTextChanged: {
                                    var val = parseFloat(text)
                                    if (!isNaN(val) && val > 0) {
                                        detailPage.cylinderDiameter = val
                                    }
                                }
                            }

                            Text {
                                text: "速度 (rpm):"
                                color: Theme.textMain
                                font.pixelSize: 20
                                font.bold: true
                            }
                            TextField {
                                id: calibrationSpeedInput
                                text: detailPage.calibrationSpeedRpm.toString()
                                font.pixelSize: 20
                                color: Theme.textMain
                                background: Rectangle {
                                    color: "transparent"
                                    border.color: Theme.borderDark
                                    border.width: 1
                                    radius: 4
                                }
                                Layout.preferredWidth: 120
                                Layout.preferredHeight: 42
                                Layout.minimumHeight: 42
                                horizontalAlignment: TextInput.AlignHCenter
                                selectByMouse: true
                                inputMethodHints: Qt.ImhDigitsOnly
                                onActiveFocusChanged: {
                                    if (activeFocus) {
                                        detailPage.openCalibrationKeyboard(calibrationSpeedInput)
                                    }
                                }
                                TapHandler {
                                    onTapped: detailPage.openCalibrationKeyboard(calibrationSpeedInput)
                                }
                                onTextChanged: {
                                    var val = parseInt(text)
                                    if (!isNaN(val) && val > 0) {
                                        detailPage.calibrationSpeedRpm = Math.min(val, 6000)
                                    }
                                }
                            }
                        }

                        ScrollView {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.preferredWidth: 690
                            Layout.fillHeight: true
                            Layout.minimumHeight: 280
                            clip: true
                            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                            ScrollBar.vertical.policy: ScrollBar.AlwaysOn
                            ScrollBar.vertical.interactive: true

                            GridLayout {
                                width: 672
                                columns: 6
                                rowSpacing: 0
                                columnSpacing: 0
                                Layout.alignment: Qt.AlignHCenter

                                Repeater {
                                    model: ["标称容积", "活塞行程", "丝杆圈数", "电机圈数", "编码器增量", "修正系数"]
                                    Rectangle {
                                        width: 112
                                        height: 44
                                        color: Theme.primaryColor
                                        border.color: Theme.borderDark
                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData
                                            color: "white"
                                            font.pixelSize: 18
                                            font.bold: true
                                        }
                                    }
                                }

                                Repeater {
                                    model: detailPage.calibrationPoints.length * 6
                                    Rectangle {
                                        property int rowIndex: Math.floor(index / 6)
                                        property int colIndex: index % 6
                                        property double volumeValue: detailPage.calibrationPoints[rowIndex]
                                        property double distanceMm: (volumeValue * 1000000.0) / (Math.PI * Math.pow(detailPage.cylinderDiameter / 2.0, 2))
                                        property double screwTurns: distanceMm / detailPage.screwLeadMm
                                        property double motorTurns: screwTurns * detailPage.totalReductionRatio
                                        property int encoderDelta: Math.round(distanceMm * detailPage.encoderUnitsPerMm)
                                        property double correctionFactor: appCore ? appCore.getVolumeTravelCorrectionFactor(volumeValue) : 1.0
                                        property string cellText: colIndex === 0 ? volumeValue.toFixed(0) + "L"
                                                                 : colIndex === 1 ? distanceMm.toFixed(2) + "mm"
                                                                 : colIndex === 2 ? screwTurns.toFixed(4)
                                                                 : colIndex === 3 ? motorTurns.toFixed(4)
                                                                 : colIndex === 4 ? encoderDelta + ""
                                                                                  : correctionFactor.toFixed(4)
                                        width: 112
                                        height: 48
                                        color: detailPage.calibrationVolume === volumeValue ? "#D9F5FF" : "transparent"
                                        border.color: detailPage.calibrationVolume === volumeValue ? Theme.primaryColor : Theme.borderDark
                                        Text {
                                            anchors.centerIn: parent
                                            visible: parent.colIndex !== 5
                                            text: parent.cellText
                                            color: Theme.textMain
                                            font.pixelSize: 18
                                            font.bold: detailPage.calibrationVolume === parent.volumeValue
                                        }
                                        TextField {
                                            id: volumeCorrectionInput
                                            anchors.centerIn: parent
                                            visible: parent.colIndex === 5
                                            width: parent.width - 10
                                            height: parent.height - 8
                                            text: parent.correctionFactor.toFixed(4)
                                            color: Theme.textMain
                                            font.pixelSize: 17
                                            font.bold: detailPage.calibrationVolume === parent.volumeValue
                                            horizontalAlignment: TextInput.AlignHCenter
                                            verticalAlignment: TextInput.AlignVCenter
                                            readOnly: true
                                            selectByMouse: false
                                            inputMethodHints: Qt.ImhFormattedNumbersOnly
                                            function commitCorrectionFactor(value) {
                                                var factor = parseFloat(value)
                                                if (!isNaN(factor) && factor > 0) {
                                                    if (appCore) {
                                                        appCore.saveVolumeTravelCorrectionFactor(parent.volumeValue, factor)
                                                        parent.correctionFactor = appCore.getVolumeTravelCorrectionFactor(parent.volumeValue)
                                                    } else {
                                                        parent.correctionFactor = factor
                                                    }
                                                }
                                                text = parent.correctionFactor.toFixed(4)
                                            }
                                            background: Rectangle {
                                                color: "transparent"
                                                border.color: volumeCorrectionInput.activeFocus ? Theme.primaryColor : "transparent"
                                                border.width: 1
                                                radius: 4
                                            }
                                            onActiveFocusChanged: {
                                                if (activeFocus) {
                                                    detailPage.openCalibrationKeyboard(volumeCorrectionInput)
                                                }
                                            }
                                            TapHandler {
                                                onTapped: detailPage.openCalibrationKeyboard(volumeCorrectionInput)
                                            }
                                        }
                                        MouseArea {
                                            anchors.fill: parent
                                            visible: parent.colIndex !== 5
                                            onClicked: detailPage.calibrationVolume = parent.volumeValue
                                        }
                                    }
                                }
                            }
                        }

                        Text {
                            property double distanceMm: (detailPage.calibrationVolume * 1000000.0) / (Math.PI * Math.pow(detailPage.cylinderDiameter / 2.0, 2))
                            property double screwTurns: distanceMm / detailPage.screwLeadMm
                            property double motorTurns: screwTurns * detailPage.totalReductionRatio
                            text: "当前选中: " + detailPage.calibrationVolume.toFixed(0) + "L    行程: " + distanceMm.toFixed(2) + " mm    丝杆: " + screwTurns.toFixed(4) + "圈    电机: " + motorTurns.toFixed(4) + "圈"
                            color: Theme.primaryColor
                            font.pixelSize: 22
                            font.bold: true
                            Layout.alignment: Qt.AlignHCenter
                        }
                    }
                }
            }

            // BOTTOM: CONTROLS
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 96
                color: Theme.panelColor
                radius: Theme.defaultRadius
                border.color: Theme.borderDark

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 12

                    // LEFT: Properties
                    RowLayout {
                        spacing: 32

                        ColumnLayout {
                            spacing: 8
                            Text { text: "FVC (L)"; color: Theme.textMuted; font.pixelSize: Theme.fontSizeNormal; Layout.alignment: Qt.AlignHCenter }
                            Text { text: curveParams.FVC.toFixed(2); color: Theme.textMain; font.pixelSize: Theme.fontSizeTitle; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                        }
                        ColumnLayout {
                            spacing: 8
                            Text { text: "PEF (L/s)"; color: Theme.textMuted; font.pixelSize: Theme.fontSizeNormal; Layout.alignment: Qt.AlignHCenter }
                            Text { text: curveParams.PEF.toFixed(2); color: Theme.textMain; font.pixelSize: Theme.fontSizeTitle; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                        }
                        ColumnLayout {
                            spacing: 8
                            Text { text: "FEV1 (L)"; color: Theme.textMuted; font.pixelSize: Theme.fontSizeNormal; Layout.alignment: Qt.AlignHCenter }
                            Text { text: curveParams.FEV1.toFixed(2); color: Theme.textMain; font.pixelSize: Theme.fontSizeTitle; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                        }
                        ColumnLayout {
                            spacing: 8
                            Text { text: "FEF2575"; color: Theme.textMuted; font.pixelSize: Theme.fontSizeNormal; Layout.alignment: Qt.AlignHCenter }
                            Text { text: curveParams.FEF2575.toFixed(2); color: Theme.textMain; font.pixelSize: Theme.fontSizeTitle; font.bold: true; Layout.alignment: Qt.AlignHCenter }
                        }
                    }

                    Item { Layout.fillWidth: true } // spacer 1

                    Item { Layout.fillWidth: true } // Push buttons to the right

                    // ACTIONS AREA: START, STOP, RESET
                    RowLayout {
                        spacing: 12
                        Layout.alignment: Qt.AlignVCenter

                        // START
                        Rectangle {
                            id: startBtn
                            Layout.preferredWidth: 124
                            Layout.preferredHeight: 58
                            radius: height / 2
                            scale: startMouseArea.pressed ? 0.94 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutBack } }
                            
                            color: isRunning ? Theme.accentGreen : (curveStartResetting ? "#F59E0B" : Theme.primaryColor)
                            opacity: startMouseArea.pressed ? 0.85 : 1.0
                            
                            Rectangle {
                                anchors.fill: parent
                                radius: parent.radius
                                color: "white"
                                opacity: 0.1
                                visible: !isRunning
                            }

                            MouseArea {
                                id: startMouseArea
                                anchors.fill: parent
                                enabled: !isRunning && !curveStartResetting
                                onClicked: {
                                    if (detailPage.chartMode === 3) {
                                        if (appCore) {
                                            isRunning = appCore.runCalibrationVolume(detailPage.calibrationVolume, detailPage.cylinderDiameter, detailPage.calibrationSpeedRpm);
                                        }
                                    } else {
                                        if (appCore) {
                                            detailPage.resetMeasuredFlowData();
                                            isRunning = appCore.startMotor(24, waveIndex + 1);
                                            if (!isRunning) detailPage.resetMeasuredFlowData();
                                            if (isRunning) detailPage.startVisualCursor();
                                        }
                                    }
                                }
                            }
                            
                            RowLayout {
                                anchors.centerIn: parent
                                spacing: 10
                                Canvas {
                                    Layout.preferredWidth: 18; Layout.preferredHeight: 18
                                    onPaint: {
                                        var ctx = getContext("2d"); ctx.reset();
                                        ctx.fillStyle = isRunning ? Theme.textDark : "white";
                                        if (isRunning) { ctx.arc(9, 9, 6, 0, Math.PI * 2); ctx.fill(); } 
                                        else { ctx.beginPath(); ctx.moveTo(4, 3); ctx.lineTo(15, 9); ctx.lineTo(4, 15); ctx.closePath(); ctx.fill(); }
                                    }
                                    Connections { target: startBtn; function onColorChanged() { startBtn.children[2].children[0].requestPaint() } }
                                }
                                Text { 
                                    text: curveStartResetting ? "复位中" : (isRunning ? "运行中" : "开始")
                                    color: isRunning ? Theme.textDark : "white"
                                    font.bold: true; font.pixelSize: 18; font.family: Theme.fontFamily
                                }
                            }
                        }

                        // STOP
                        Rectangle {
                            id: stopBtn
                            Layout.preferredWidth: 124
                            Layout.preferredHeight: 58
                            radius: height / 2
                            scale: stopMouseArea.pressed ? 0.94 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutBack } }
                            
                            color: stopMouseArea.pressed ? Qt.rgba(1, 1, 1, 0.05) : "transparent"
                            border.color: isRunning ? "#FF4D4F" : Theme.textMuted
                            border.width: 1.5
                            
                            MouseArea {
                                id: stopMouseArea
                                anchors.fill: parent
                                onClicked: {
                                    if (appCore) {
                                        appCore.stopMotor();
                                        isRunning = false;
                                    }
                                }
                            }

                            RowLayout {
                                anchors.centerIn: parent
                                spacing: 10
                                Rectangle { width: 14; height: 14; radius: 2; color: isRunning ? "#FF4D4F" : Theme.textMuted }
                                Text { 
                                    text: "停止"
                                    color: isRunning ? "#FF4D4F" : Theme.textMuted
                                    font.bold: true; font.pixelSize: 18; font.family: Theme.fontFamily 
                                }
                            }
                        }

                        // RESET
                        Rectangle {
                            Layout.preferredWidth: 124
                            Layout.preferredHeight: 58
                            radius: height / 2
                            scale: resetMouseArea.pressed ? 0.94 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutBack } }
                            
                            color: resetMouseArea.pressed ? Qt.rgba(1, 1, 1, 0.05) : "transparent"
                            border.color: Theme.textMuted
                            border.width: 1.5
                            
                            MouseArea {
                                id: resetMouseArea
                                anchors.fill: parent
                                enabled: !curveStartResetting
                                onClicked: {
                                    isRunning = false;
                                    if (appCore) {
                                        if (detailPage.chartMode === 3)
                                            appCore.requestCalibration(detailPage.calibrationSpeedRpm);
                                        else
                                            appCore.requestSelectedCurveCalibration(24, waveIndex + 1, detailPage.calibrationSpeedRpm);
                                    }
                                }
                            }

                            RowLayout {
                                anchors.centerIn: parent
                                spacing: 10
                                Canvas {
                                    width: 18; height: 18
                                    onPaint: {
                                        var ctx = getContext("2d"); ctx.reset();
                                        ctx.strokeStyle = Theme.textMuted; ctx.lineWidth = 2;
                                        ctx.beginPath(); ctx.arc(9, 9, 6, -Math.PI/2, Math.PI); ctx.stroke();
                                        ctx.fillStyle = Theme.textMuted; ctx.beginPath();
                                        ctx.moveTo(9, 0); ctx.lineTo(13, 3); ctx.lineTo(9, 6); ctx.fill();
                                    }
                                }
                                Text { 
                                    text: curveStartResetting ? "复位中" : "复位"
                                    color: Theme.textMuted
                                    font.bold: true; font.pixelSize: 18; font.family: Theme.fontFamily 
                                }
                            }
                        }

                        // COVER
                        Rectangle {
                            id: coverBtn
                            Layout.preferredWidth: 170
                            Layout.preferredHeight: 58
                            radius: height / 2
                            scale: coverMouseArea.pressed ? 0.94 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutBack } }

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
                                font.family: Theme.fontFamily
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
        x: (detailPage.width - width) / 2
        y: (detailPage.height - height) / 2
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
        id: volumeResetPromptDialog
        modal: true
        closePolicy: Popup.NoAutoClose
        z: 2600
        x: (detailPage.width - width) / 2
        y: (detailPage.height - height) / 2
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
                font.pixelSize: 20
                font.bold: true
                Layout.fillWidth: true
            }
            Text {
                text: detailPage.volumeResetPromptMessage
                color: Theme.textMuted
                font.pixelSize: 15
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Button {
                text: "知道了"
                Layout.fillWidth: true
                onClicked: volumeResetPromptDialog.close()
            }
        }
    }

    NumericKeypadPopup {
        id: calibrationKeyboard
        z: 3000
        onAccepted: detailPage.commitCalibrationInput(value)
        onCancelled: detailPage.closeCalibrationKeyboard()
    }
}
