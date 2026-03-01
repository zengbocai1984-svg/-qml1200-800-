import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Item {
    id: detailPage
    width: 1280 - Theme.sidebarWidth
    height: 800

    property int waveIndex: 0
    property string waveTitle: "WAVE " + (waveIndex < 9 ? "0"+(waveIndex+1) : (waveIndex+1))
    property int chartMode: 0 // 0: Flow-Time, 1: Flow-Volume, 2: Volume-Time

    property var curveData: []
    property var curveParams: ({FVC: 0, FEV1: 0, PEF: 0, FEF2575: 0})
    property double minX: 0
    property double maxX: 12
    property double minY: -5
    property double maxY: 15
    property bool isRunning: false
    property double currentTime: appCore ? appCore.currentTime : 0

    onCurrentTimeChanged: {
        if (isRunning) canvas.requestPaint()
    }

    function updateCurveData() {
        if (!appCore) return
        var data = appCore.getATS26PreviewData(waveIndex, chartMode)
        if (!data || data.length === 0) return
        curveData = data
        curveParams = appCore.getATS26CurveParams(waveIndex)
        
        var vMinX = 999999, vMaxX = -999999
        var vMinY = 999999, vMaxY = -999999
        
        for (var i = 0; i < curveData.length; i++) {
            var pt = curveData[i]
            if (pt.x < vMinX) vMinX = pt.x
            if (pt.x > vMaxX) vMaxX = pt.x
            if (pt.y < vMinY) vMinY = pt.y
            if (pt.y > vMaxY) vMaxY = pt.y
        }
        
        if (isRunning && currentTime > vMaxX) vMaxX = currentTime

        var padX = (vMaxX - vMinX) * 0.1 || 1
        var padY = (vMaxY - vMinY) * 0.1 || 1
        
        minX = vMinX - padX
        maxX = vMaxX + padX
        minY = vMinY - padY
        maxY = vMaxY + padY
        
        canvas.requestPaint()
    }

    onChartModeChanged: updateCurveData()
    Component.onCompleted: updateCurveData()

    Connections {
        target: appCore
        function onSimulationFinished() {
            isRunning = false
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
                    onClicked: detailPage.StackView.view.pop()
                }
            }

            Text {
                text: "ATS-26 详情"
                font.pixelSize: Theme.fontSizeTitle
                font.family: Theme.fontFamily
                font.bold: true
                color: Theme.textMain
            }

            Text {
                text: detailPage.waveTitle
                font.pixelSize: Theme.fontSizeTitle
                font.family: Theme.fontFamily
                color: Theme.primaryColor
            }

            Item { Layout.fillWidth: true }

            RowLayout {
                spacing: 4
                Repeater {
                    model: ["流速 - 时间", "流速 - 容积", "容积 - 时间"]
                    Rectangle {
                        Layout.preferredWidth: 150
                        Layout.preferredHeight: 32
                        radius: 16
                        color: detailPage.chartMode === index ? Theme.primaryColor : "transparent"
                        border.color: detailPage.chartMode === index ? Theme.primaryColor : Theme.borderDark
                        Text {
                            anchors.centerIn: parent
                            text: modelData
                            color: detailPage.chartMode === index ? "white" : Theme.textMuted
                            font.pixelSize: 16
                        }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: detailPage.chartMode = index
                        }
                    }
                }
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 24

            // CHART AREA
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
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
                            if (!curveData || curveData.length < 2) return
                            
                            ctx.strokeStyle = Theme.primaryColor
                            ctx.lineWidth = 3
                            ctx.beginPath()
                            
                            var rangeX = (maxX - minX) || 1
                            var rangeY = (maxY - minY) || 1
                            
                            for (var i = 0; i < curveData.length; i++) {
                                var px = (curveData[i].x - minX) * width / rangeX
                                var py = (maxY - curveData[i].y) * height / rangeY
                                if (i === 0) ctx.moveTo(px, py)
                                else ctx.lineTo(px, py)
                            }
                            ctx.stroke()
                            
                            if (isRunning || currentTime > 0) {
                                var curX = (currentTime - minX) * width / rangeX
                                ctx.beginPath()
                                ctx.strokeStyle = Theme.accentGreen
                                ctx.setLineDash([5, 5])
                                ctx.moveTo(curX, 0)
                                ctx.lineTo(curX, height)
                                ctx.stroke()
                                ctx.setLineDash([])
                            }
                        }
                    }
                }
            }

            // CONTROLS AREA
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 120
                color: Theme.panelColor
                radius: Theme.defaultRadius
                border.color: Theme.borderDark

                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 24
                    spacing: 24

                    RowLayout {
                        spacing: 48
                        ColumnLayout {
                            spacing: 8
                            Text { text: "FVC (L)"; color: Theme.textMuted }
                            Text { 
                                text: curveParams.FVC.toFixed(2)
                                font.bold: true
                                font.pixelSize: 24
                                color: Theme.textMain
                            }
                        }
                        ColumnLayout {
                            spacing: 8
                            Text { text: "PEF (L/s)"; color: Theme.textMuted }
                            Text { 
                                text: curveParams.PEF.toFixed(2)
                                font.bold: true
                                font.pixelSize: 24
                                color: Theme.textMain
                            }
                        }
                        ColumnLayout {
                            spacing: 8
                            Text { text: "FEV1 (L)"; color: Theme.textMuted }
                            Text { 
                                text: curveParams.FEV1.toFixed(2)
                                font.bold: true
                                font.pixelSize: 24
                                color: Theme.textMain
                            }
                        }
                    }

                    Item { Layout.fillWidth: true } // spacer 1

                    Item { Layout.fillWidth: true } // spacer 1
                    Item { Layout.fillWidth: true } // Push buttons to the right

                    // ACTIONS AREA: START, STOP, RESET
                    RowLayout {
                        spacing: 20
                        Layout.alignment: Qt.AlignVCenter

                        // START
                        Rectangle {
                            id: startBtn
                            Layout.preferredWidth: 140
                            Layout.fillHeight: true
                            radius: height / 2
                            scale: startMouseArea.pressed ? 0.94 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutBack } }
                            
                            color: isRunning ? Theme.accentGreen : Theme.primaryColor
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
                                onClicked: {
                                    if (appCore) {
                                        appCore.startMotor(26, waveIndex + 1);
                                        isRunning = true;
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
                                    text: isRunning ? "运行中" : "开始"
                                    color: isRunning ? Theme.textDark : "white"
                                    font.bold: true; font.pixelSize: 18; font.family: Theme.fontFamily
                                }
                            }
                        }

                        // STOP
                        Rectangle {
                            id: stopBtn
                            Layout.preferredWidth: 140
                            Layout.fillHeight: true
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
                            Layout.preferredWidth: 140
                            Layout.fillHeight: true
                            radius: height / 2
                            scale: resetMouseArea.pressed ? 0.94 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150; easing.type: Easing.OutBack } }
                            
                            color: resetMouseArea.pressed ? Qt.rgba(1, 1, 1, 0.05) : "transparent"
                            border.color: Theme.textMuted
                            border.width: 1.5
                            
                            MouseArea {
                                id: resetMouseArea
                                anchors.fill: parent
                                onClicked: {
                                    isRunning = false;
                                    if (appCore) appCore.requestCalibration();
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
                                    text: "复位"
                                    color: Theme.textMuted
                                    font.bold: true; font.pixelSize: 18; font.family: Theme.fontFamily 
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
