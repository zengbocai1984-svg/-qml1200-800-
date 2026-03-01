import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Item {
    id: page
    width: 1280 - Theme.sidebarWidth
    height: 800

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

            Text {
                text: "标准呼吸模拟器"
                font.pixelSize: Theme.fontSizeTitle
                font.family: Theme.fontFamily
                font.bold: true
                color: Theme.textMain
                Layout.alignment: Qt.AlignVCenter
            }

            Rectangle {
                Layout.preferredWidth: 2
                Layout.preferredHeight: 24
                color: Theme.borderDark
                Layout.leftMargin: 12
                Layout.rightMargin: 12
            }

            Text {
                text: "C1-C13"
                font.pixelSize: Theme.fontSizeTitle
                font.family: Theme.fontFamily
                color: Theme.textMuted
                Layout.alignment: Qt.AlignVCenter
            }

            Item { Layout.fillWidth: true }

            // THEME TOGGLE
            Rectangle {
                Layout.preferredHeight: 36
                Layout.preferredWidth: 150
                color: Theme.panelColor
                border.color: Theme.borderDark
                radius: 18
                MouseArea {
                    anchors.fill: parent
                    onClicked: Theme.isDarkMode = !Theme.isDarkMode
                }
                RowLayout {
                    anchors.fill: parent
                    anchors.margins: 4
                    spacing: 0
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 14
                        color: !Theme.isDarkMode ? Theme.primaryColor : "transparent"
                        Text { anchors.centerIn: parent; text: "亮"; color: !Theme.isDarkMode ? "white" : Theme.textMuted; font.pixelSize: 16 }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 14
                        color: Theme.isDarkMode ? Theme.accentGreen : "transparent"
                        Text { anchors.centerIn: parent; text: "暗"; color: Theme.isDarkMode ? Theme.sidebarColor : Theme.textMuted; font.pixelSize: 14 }
                    }
                }
            }
        }

        // GRID OF CHARTS (C1-C13 has 13 waves)
        GridLayout {
            id: grid
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: 6
            rowSpacing: 12
            columnSpacing: 12

            Repeater {
                model: 13

                    Rectangle {
                        id: cardBG
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        color: gridMouseArea.pressed ? Qt.darker(Theme.panelColor, 1.05) : Theme.panelColor
                        radius: Theme.defaultRadius
                        border.color: gridMouseArea.pressed ? Theme.primaryColor : Theme.borderDark
                        border.width: 1
                        
                        scale: gridMouseArea.pressed ? 0.98 : 1.0
                        Behavior on scale { NumberAnimation { duration: 100 } }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 4
                            
                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: "CURVE"
                                    color: Theme.isDarkMode ? "#B3E600" : Theme.textMuted
                                    font.pixelSize: 12
                                    font.bold: true
                                    Layout.alignment: Qt.AlignBaseline
                                }
                                Text {
                                    text: (index < 9 ? "0"+(index+1) : (index+1))
                                    color: Theme.primaryColor
                                    font.pixelSize: 16
                                    font.bold: true
                                    Layout.alignment: Qt.AlignBaseline
                                }
                                Item { Layout.fillWidth: true }
                            }
                            
                            Text {
                                text: "Flow (L/s)"
                                color: Theme.textMuted
                                font.pixelSize: 10
                            }

                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                Layout.topMargin: 4
                                
                                Canvas {
                                    id: cardCanvas
                                    anchors.fill: parent
                                    property var previewData: []
                                    property double minX: 0
                                    property double maxX: 15
                                    property double minY: -1
                                    property double maxY: 10
                                    
                                    Component.onCompleted: {
                                        if (appCore) {
                                            var data = appCore.getC1C13PreviewData(index, 0); 
                                            if (data && data.length > 0) {
                                                var vMinX = 999999, vMaxX = -999999;
                                                var vMinY = 999999, vMaxY = -999999;
                                                for(var i=0; i<data.length; i++) {
                                                    if(data[i].x < vMinX) vMinX = data[i].x;
                                                    if(data[i].x > vMaxX) vMaxX = data[i].x;
                                                    if(data[i].y < vMinY) vMinY = data[i].y;
                                                    if(data[i].y > vMaxY) vMaxY = data[i].y;
                                                }
                                                minX = vMinX;
                                                maxX = Math.max(vMaxX, 10);
                                                minY = vMinY - 0.5;
                                                maxY = vMaxY + 0.5;
                                                previewData = data;
                                                requestPaint();
                                            }
                                        }
                                    }

                                    onPaint: {
                                        var ctx = getContext("2d");
                                        ctx.clearRect(0, 0, width, height);
                                        if (!previewData || previewData.length < 2) return;

                                        ctx.strokeStyle = Theme.primaryColor;
                                        ctx.lineWidth = 1.2;
                                        ctx.beginPath();
                                        
                                        var margin = 2;
                                        var drawW = width - 2 * margin;
                                        var drawH = height - 2 * margin;
                                        var rangeX = (maxX - minX) || 1;
                                        var rangeY = (maxY - minY) || 1;

                                        for (var i = 0; i < previewData.length; i++) {
                                            var px = margin + (previewData[i].x - minX) * drawW / rangeX;
                                            var py = height - margin - (previewData[i].y - minY) * drawH / rangeY;
                                            if (i === 0) ctx.moveTo(px, py);
                                            else ctx.lineTo(px, py);
                                        }
                                        ctx.stroke();

                                        // Zero line
                                        if (minY < 0 && maxY > 0) {
                                            var zeroY = height - margin - (0 - minY) * drawH / rangeY;
                                            ctx.beginPath();
                                            ctx.strokeStyle = Theme.gridLineColor;
                                            ctx.lineWidth = 0.5;
                                            ctx.moveTo(margin, zeroY);
                                            ctx.lineTo(width - margin, zeroY);
                                            ctx.stroke();
                                        }
                                    }
                                }
                            }
                        }

                        MouseArea {
                            id: gridMouseArea
                            anchors.fill: parent
                            onClicked: {
                                stackView.push("qrc:/qml/pages/C1C13DetailPage.qml", { "waveIndex": index })
                            }
                        }
                    }
            }
            
            // Fillers to keep grid alignment if rows are incomplete
            Repeater {
                model: (grid.columns - (13 % grid.columns)) % grid.columns
                Item { Layout.fillWidth: true; Layout.fillHeight: true }
            }
        }

        // FOOTER
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 20
            Text { text: "C1-C13 ISO 26782-2009 STANDARD WAVEFORMS"; color: Theme.textMuted; font.pixelSize: 10; font.bold: true }
            Item { Layout.fillWidth: true }
            Text { text: "13 STANDARD CURVES LOADED"; color: Theme.textMuted; font.pixelSize: 10; font.bold: true }
        }
    }
}
