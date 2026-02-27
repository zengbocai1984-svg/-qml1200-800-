import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Item {
    id: page
    width: 1200 - Theme.sidebarWidth
    height: 800

    Rectangle {
        anchors.fill: parent
        color: Theme.backgroundColor
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 20

        // TOP HEADER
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
                text: "ATS-24 STANDARD"
                font.pixelSize: Theme.fontSizeTitle
                font.family: Theme.fontFamily
                // font.bold: true
                color: Theme.textMuted
                Layout.alignment: Qt.AlignVCenter
            }

            Item { Layout.fillWidth: true } // spacer

            // THEME TOGGLE BUTTON
            Rectangle {
                Layout.preferredHeight: 36
                Layout.preferredWidth: 100
                Layout.leftMargin: 20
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
                        Text { anchors.centerIn: parent; text: "☀"; color: !Theme.isDarkMode ? "white" : Theme.textMuted; font.pixelSize: 16 }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 14
                        color: Theme.isDarkMode ? Theme.accentGreen : "transparent"
                        Text { anchors.centerIn: parent; text: "🌙"; color: Theme.isDarkMode ? Theme.sidebarColor : Theme.textMuted; font.pixelSize: 14 }
                    }
                }
            }

            // RUN SIMULATION BUTTON
            Rectangle {
                Layout.preferredHeight: 36
                Layout.preferredWidth: 160
                Layout.leftMargin: 12
                color: "transparent"
                border.color: Theme.borderDark
                radius: 4
                RowLayout {
                    anchors.centerIn: parent
                    spacing: 8
                    Text { text: "▶"; color: Theme.primaryColor; font.pixelSize: 12 }
                    Text { text: "RUN SIMULATION"; color: Theme.primaryColor; font.pixelSize: 12; font.bold: true }
                }
            }
        }

        // GRID OF CHARTS
        GridLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            columns: 6
            rowSpacing: 12
            columnSpacing: 12

            Repeater {
                model: 24

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Theme.panelColor
                    radius: Theme.defaultRadius
                    border.color: index === 0 ? Theme.accentGreen : Theme.borderDark
                    border.width: 1

                    // Added a mouse area for future interaction
                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            page.StackView.view.push("qrc:/qml/pages/ATS24DetailPage.qml", { "waveIndex": index })
                        }
                    }
                    
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 4
                        
                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "WAVE " + (index < 9 ? "0"+(index+1) : (index+1))
                                color: index === 0 ? Theme.accentGreen : Theme.textMuted
                                font.pixelSize: 12
                                font.bold: true
                            }
                            Item { Layout.fillWidth: true }
                            Rectangle {
                                visible: index === 0
                                width: 4; height: 4; radius: 2
                                color: Theme.accentGreen
                            }
                            Text {
                                text: "•••"
                                color: Theme.textMuted
                                font.pixelSize: 14
                            }
                        }
                        
                        Text {
                            text: "Flow (L/s)"
                            color: Theme.textMuted
                            font.pixelSize: 10
                        }

                        // Chart area mockup placeholder
                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.topMargin: 4
                            
                            // Mock Grid
                            Repeater {
                                model: 10
                                Rectangle {
                                    y: parent.height / 10 * index
                                    width: parent.width
                                    height: 1
                                    color: Theme.gridLineColor
                                    visible: index > 0
                                }
                            }
                            Repeater {
                                model: 20
                                Rectangle {
                                    x: parent.width / 20 * index
                                    height: parent.height
                                    width: 1
                                    color: Theme.gridLineColor
                                    visible: index > 0
                                }
                            }
                            
                            // Real Curve Drawing for Preview
                            Canvas {
                                id: cardCanvas
                                anchors.fill: parent
                                property var previewData: []
                                property double minX: 0
                                property double maxX: 30
                                property double minY: -5
                                property double maxY: 10
                                
                                // Fetch data once when component is ready or index is set
                                Component.onCompleted: {
                                    if (appCore) {
                                        // Use 1.0s density for thumbnails (very lightweight)
                                        // Mode 0: Flow-Time
                                        var data = appCore.getATS24PreviewData(index, 0); 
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
                                            maxX = vMaxX > 0 ? vMaxX : 30;
                                            minY = vMinY;
                                            maxY = vMaxY > 0 ? vMaxY : 10;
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
                                    
                                    var margin = 4;
                                    var drawW = width - 2 * margin;
                                    var drawH = height - 2 * margin;
                                    
                                    var rangeX = (maxX - minX) || 1;
                                    var rangeY = (maxY - minY) || 1;

                                    for (var i = 0; i < previewData.length; i++) {
                                        var px = margin + (previewData[i].x - minX) * drawW / rangeX;
                                        // Standard mapping: maxY is at top (margin), minY is at bottom (height-margin)
                                        var py = height - margin - (previewData[i].y - minY) * drawH / rangeY;
                                        
                                        if (i === 0) ctx.moveTo(px, py);
                                        else ctx.lineTo(px, py);
                                    }
                                    ctx.stroke();
                                    
                                    // Optional: Draw zero line if visible in range
                                    if (minY < 0 && maxY > 0) {
                                        var zeroY = height - margin - (0 - minY) * drawH / rangeY;
                                        ctx.beginPath();
                                        ctx.strokeStyle = Theme.gridLineColor;
                                        ctx.lineWidth = 0.5;
                                        ctx.setLineDash([2, 2]);
                                        ctx.moveTo(margin, zeroY);
                                        ctx.lineTo(width - margin, zeroY);
                                        ctx.stroke();
                                        ctx.setLineDash([]);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // FOOTER 
        RowLayout {
            Layout.fillWidth: true
            Layout.preferredHeight: 20
            
            RowLayout {
                spacing: 8
                Rectangle { width: 8; height: 8; radius: 4; color: Theme.accentGreen }
                Text { text: "SYSTEM READY"; color: Theme.textMuted; font.pixelSize: 10; font.bold: true }
                
                Item{ width: 16; height: 1 } // Space
                
                Rectangle { width: 8; height: 8; radius: 4; color: Theme.primaryColor }
                Text { text: "SIMULATOR ACTIVE"; color: Theme.textMuted; font.pixelSize: 10; font.bold: true }
            }

            Item { Layout.fillWidth: true } // spacer
            
            RowLayout {
                spacing: 16
                Text { text: "COORD: 120.4, 45.2"; color: Theme.textMuted; font.pixelSize: 10; font.bold: true }
                Text { text: "LATENCY: 12MS"; color: Theme.textMuted; font.pixelSize: 10; font.bold: true }
            }
        }
    }
}
