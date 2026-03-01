import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Item {
    id: detailPage
    width: 1200 - Theme.sidebarWidth
    height: 800

    property int waveIndex: 0
    property string waveTitle: "WAVE " + (waveIndex < 9 ? "0"+(waveIndex+1) : (waveIndex+1))
    property int chartMode: 0 // 0: Flow-Time, 1: Flow-Volume, 2: Volume-Time

    property var curveData: []
    property var curveParams: ({FVC: 0, FEV1: 0, PEF: 0, FEF2575: 0})
    property double minX: 0
    property double maxX: 10
    property double minY: -5
    property double maxY: 10
    property bool isRunning: false
    property double currentTime: appCore ? appCore.currentTime : 0

    onCurrentTimeChanged: {
        if (isRunning) canvas.requestPaint();
    }

    function updateCurveData() {
        if (!appCore) return;
        var data = appCore.getATS24PreviewData(waveIndex, chartMode);
        if (!data || data.length === 0) return;
        curveData = data;
        curveParams = appCore.getATS24CurveParams(waveIndex);
        
        // Calculate dynamic scale
        var vMinX = 999999, vMaxX = -999999;
        var vMinY = 999999, vMaxY = -999999;
        
        for (var i = 0; i < curveData.length; i++) {
            var pt = curveData[i];
            if (pt.x < vMinX) vMinX = pt.x;
            if (pt.x > vMaxX) vMaxX = pt.x;
            if (pt.y < vMinY) vMinY = pt.y;
            if (pt.y > vMaxY) vMaxY = pt.y;
        }
        
        // Ensure progress time is included in X range if running
        if (isRunning && currentTime > vMaxX) vMaxX = currentTime;

        // Add 10% padding
        var padX = (vMaxX - vMinX) * 0.1 || 1;
        var padY = (vMaxY - vMinY) * 0.1 || 1;
        
        minX = vMinX - padX;
        maxX = vMaxX + padX;
        minY = vMinY - padY;
        maxY = vMaxY + padY;
        
        canvas.requestPaint();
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
                    model: ["流速 - 时间", "流速 - 容积", "容积 - 时间"]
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

            // TOP: CHART AREA
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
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
                        Text {
                            text: "•••"
                            color: Theme.textMuted
                            font.pixelSize: 20
                        }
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

                                ctx.strokeStyle = Theme.primaryColor;
                                ctx.lineWidth = 3;
                                ctx.beginPath();

                                var rangeX = maxX - minX;
                                var rangeY = maxY - minY;
                                if (rangeX <= 0) rangeX = 1;
                                if (rangeY <= 0) rangeY = 1;

                                for (var i = 0; i < curveData.length; i++) {
                                    var pt = curveData[i];
                                    // Map X: [minX, maxX] -> [0, width]
                                    var px = (pt.x - minX) * width / rangeX;
                                    // Map Y: [minY, maxY] -> [height, 0] (Canvas Y is down)
                                    var py = (maxY - pt.y) * height / rangeY;
                                    
                                    if (i === 0) ctx.moveTo(px, py);
                                    else ctx.lineTo(px, py);
                                }
                                ctx.stroke();
                                
                                // Draw real-time cursor
                                if (isRunning || currentTime > 0) {
                                    var curX = (currentTime - minX) * width / rangeX;
                                    ctx.beginPath();
                                    ctx.strokeStyle = Theme.accentGreen;
                                    ctx.lineWidth = 1;
                                    ctx.setLineDash([5, 5]);
                                    ctx.moveTo(curX, 0);
                                    ctx.lineTo(curX, height);
                                    ctx.stroke();
                                    ctx.setLineDash([]);
                                    
                                    // Draw current point dot
                                    // We need to find the flow/volume at currentTime
                                    // For now, just show the vertical line
                                }
                            }
                        }
                    }
                }
            }

            // BOTTOM: CONTROLS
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

                    // LEFT: Properties
                    RowLayout {
                        spacing: 48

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

                    // CENTER: START
                    Rectangle {
                        Layout.preferredWidth: 160
                        Layout.fillHeight: true
                        radius: 8
                        scale: startMouseArea.pressed ? 0.92 : 1.0
                        Behavior on scale { NumberAnimation { duration: 150 } }
                        
                        color: {
                            var baseColor = isRunning ? Theme.accentGreen : Theme.primaryColor
                            return startMouseArea.pressed ? Qt.darker(baseColor, 1.25) : baseColor
                        }

                        MouseArea {
                            id: startMouseArea
                            anchors.fill: parent
                            onClicked: {
                                if (appCore) {
                                    appCore.startMotor(24, waveIndex + 1);
                                    isRunning = true;
                                }
                            }
                        }
                        
                        RowLayout {
                            anchors.centerIn: parent
                            spacing: 12
                            Text { 
                                text: isRunning ? "●" : "▶"
                                color: isRunning ? Theme.textDark : "white"
                                font.pixelSize: 18 
                            }
                            Text { 
                                text: isRunning ? "运行中" : "开始"
                                color: isRunning ? Theme.textDark : "white"
                                font.bold: true
                                font.pixelSize: Theme.fontSizeLarge 
                            }
                        }
                    }

                    Item { Layout.fillWidth: true } // spacer 2

                    // RIGHT: BUTTONS (STOP, RESET)
                    RowLayout {
                        spacing: 16

                        // STOP
                        Rectangle {
                            Layout.preferredWidth: 140
                            Layout.fillHeight: true
                            radius: 8
                            scale: stopMouseArea.pressed ? 0.92 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }
                            
                            color: stopMouseArea.pressed ? Qt.rgba(1, 1, 1, 0.1) : "transparent"
                            border.color: stopMouseArea.pressed ? Theme.primaryColor : Theme.textMuted
                            border.width: 2
                            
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
                                spacing: 12
                                Text { text: "■"; color: Theme.textMain; font.pixelSize: 18 }
                                Text { text: "停止"; color: Theme.textMain; font.bold: true; font.pixelSize: Theme.fontSizeLarge }
                            }
                        }

                        // RESET
                        Rectangle {
                            Layout.preferredWidth: 140
                            Layout.fillHeight: true
                            radius: 8
                            scale: resetMouseArea.pressed ? 0.92 : 1.0
                            Behavior on scale { NumberAnimation { duration: 150 } }
                            
                            color: resetMouseArea.pressed ? Qt.rgba(1, 1, 1, 0.1) : "transparent"
                            border.color: resetMouseArea.pressed ? Theme.primaryColor : Theme.textMuted
                            border.width: 2
                            
                            MouseArea {
                                id: resetMouseArea
                                anchors.fill: parent
                                onClicked: {
                                    isRunning = false;
                                    if (appCore) appCore.requestCalibration(); // Using as Reset
                                }
                            }

                            RowLayout {
                                anchors.centerIn: parent
                                spacing: 12
                                Text { text: "↺"; color: Theme.textMain; font.pixelSize: 18 }
                                Text { text: "复位"; color: Theme.textMain; font.bold: true; font.pixelSize: Theme.fontSizeLarge }
                            }
                        }
                    }
                }
            }
        }
    }
}
