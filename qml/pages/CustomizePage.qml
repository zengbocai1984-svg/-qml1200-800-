import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."
import "../components"

Item {
    id: page
    width: parent ? parent.width : 0
    height: parent ? parent.height : 0
    property Item passwordKeyboardTarget: null
    property int screenBrightness: 100
    property bool brightnessReady: false

    Component.onCompleted: {
        screenBrightness = appCore.getScreenBrightness()
        brightnessReady = true
    }

    // ── background ─────────────────────────────────────────────────────────
    Rectangle { anchors.fill: parent; color: Theme.backgroundColor }

    // ── connection signals ──────────────────────────────────────────────────
    Connections {
        target: wifiManager
        function onNetworksChanged(networks) {
            networkListModel.clear()
            for (var i = 0; i < networks.length; i++) {
                var n = networks[i]
                networkListModel.append({
                    "ssid":   n.ssid   || "",
                    "signal": n.signal || 0,
                    "secure": n.secure || false,
                    "active": n.active || false
                })
            }
        }
        function onConnectResult(success, message) {
            connectStatusText.text = message
            connectStatusText.color = success ? "#2DCE89" : "#FF4D4D"
            connectDialog.visible = false
            wifiManager.refreshStatus()
        }
    }

    ListModel { id: networkListModel }

    // ── connect dialog ──────────────────────────────────────────────────────
    Rectangle {
        id: connectDialog
        visible: false
        anchors.centerIn: parent
        anchors.verticalCenterOffset: page.passwordKeyboardTarget ? -170 : 0
        width: 380; height: 220
        radius: 16
        color: Theme.panelColor
        border.color: Theme.primaryColor
        border.width: 1
        z: 100

        property string targetSsid: ""

        onVisibleChanged: {
            if (!visible)
                page.passwordKeyboardTarget = null
        }

        ColumnLayout {
            anchors.fill: parent; anchors.margins: 24; spacing: 16
            Text { text: "连接到 WiFi"; color: Theme.primaryColor; font.bold: true; font.pixelSize: 18; Layout.alignment: Qt.AlignHCenter }
            Text { id: dialogSsidLabel; text: connectDialog.targetSsid; color: Theme.textMain; font.pixelSize: 14; Layout.alignment: Qt.AlignHCenter }

            // Password field
            Rectangle {
                Layout.fillWidth: true; height: 46; radius: 8
                color: Theme.backgroundColor; border.color: Theme.borderDark; border.width: 1
                TextField {
                    id: passwordInput
                    anchors { fill: parent; margins: 4 }
                    placeholderText: "请输入密码（留空表示开放网络）"
                    color: Theme.textMain
                    font.pixelSize: 14
                    echoMode: TextInput.Password
                    background: Item {}
                    onActiveFocusChanged: {
                        if (activeFocus)
                            page.passwordKeyboardTarget = passwordInput
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true; spacing: 12
                // Cancel Button (Reset to simple)
                Rectangle {
                    Layout.fillWidth: true; height: 42; radius: 8
                    color: Theme.backgroundColor; border.color: Theme.borderDark; border.width: 1
                    Text { anchors.centerIn: parent; text: "取消"; color: Theme.textMain; font.bold: true; font.pixelSize: 14 }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            page.passwordKeyboardTarget = null
                            connectDialog.visible = false
                        }
                    }
                }
                // Connect Button (Keep enhanced animation)
                Rectangle {
                    id: connectBtn
                    Layout.fillWidth: true; height: 42; radius: 8
                    color: "#18A9E6"

                    states: [
                        State {
                            name: "pressed"
                            when: connectMouse.pressed
                            PropertyChanges { target: connectBtn; scale: 0.92; color: Qt.darker("#18A9E6", 1.3) }
                        }
                    ]
                    transitions: Transition {
                        NumberAnimation { property: "scale"; duration: 80 }
                        ColorAnimation { duration: 80 }
                    }

                    Text { anchors.centerIn: parent; text: "连接"; color: "white"; font.bold: true; font.pixelSize: 14 }
                    MouseArea {
                        id: connectMouse
                        anchors.fill: parent
                        onClicked: {
                            // Delay to ensure animation is visible before connection starts
                            connectActionTimer.start()
                        }
                        Timer {
                            id: connectActionTimer
                            interval: 120
                            onTriggered: wifiManager.connectToNetwork(connectDialog.targetSsid, passwordInput.text)
                        }
                    }
                }
            }
        }
    }

    // ── main scroll content ─────────────────────────────────────────────────
    ScrollView {
        anchors.fill: parent
        contentWidth: parent.width
        clip: true

        ColumnLayout {
            width: page.width
            spacing: 20
            anchors.margins: 32

            // padding top
            Item { Layout.preferredHeight: 8 }

            // ══ SECTION: WiFi ════════════════════════════════════════════════
            RowLayout {
                Layout.leftMargin: 32; Layout.rightMargin: 32
                Layout.fillWidth: true
                Text { text: "网络设置"; color: Theme.primaryColor; font.bold: true; font.pixelSize: 20 }
                Item { Layout.fillWidth: true }
                // current connection status chip
                Rectangle {
                    width: 150; height: 32; radius: 16
                    color: wifiManager.connected ? "#2DCE89" : Theme.borderDark
                    RowLayout {
                        anchors.centerIn: parent; spacing: 8
                        // WiFi Icon (Drawing)
                        Item {
                            width: 18; height: 14
                            Row {
                                anchors.fill: parent; spacing: 2
                                Rectangle { width: 3; height: 4; radius: 1; color: "white"; anchors.bottom: parent.bottom; opacity: wifiManager.connected ? 1.0 : 0.4 }
                                Rectangle { width: 3; height: 7; radius: 1; color: "white"; anchors.bottom: parent.bottom; opacity: wifiManager.connected ? 1.0 : 0.4 }
                                Rectangle { width: 3; height: 10; radius: 1; color: "white"; anchors.bottom: parent.bottom; opacity: wifiManager.connected ? 1.0 : 0.4 }
                                Rectangle { width: 3; height: 14; radius: 1; color: "white"; anchors.bottom: parent.bottom; opacity: wifiManager.connected ? 1.0 : 0.4 }
                            }
                            // Crossed Circle if disconnected
                            Rectangle {
                                anchors.centerIn: parent; visible: !wifiManager.connected
                                width: 14; height: 14; radius: 7; color: "transparent"
                                border.color: "#FF4D4D"; border.width: 2
                                Rectangle { anchors.centerIn: parent; width: 12; height: 2; color: "#FF4D4D"; rotation: 45 }
                            }
                        }
                        Text { text: wifiManager.connected ? wifiManager.currentSsid : "未连接"; color: "white"; font.bold: true; font.pixelSize: 13 }
                    }
                }
            }

            // WiFi card
            Rectangle {
                Layout.leftMargin: 32; Layout.rightMargin: 32
                Layout.fillWidth: true
                Layout.preferredHeight: wifiContent.implicitHeight + 32
                color: Theme.panelColor; radius: Theme.defaultRadius
                border.color: Theme.borderDark; border.width: 1

                ColumnLayout {
                    id: wifiContent
                    anchors { fill: parent; margins: 16 }
                    spacing: 12

                    // IP / Signal row
                    RowLayout {
                        Layout.fillWidth: true; spacing: 20
                        ColumnLayout {
                            Text { text: "IP 地址"; color: Theme.textMuted; font.pixelSize: 12 }
                            Text { text: wifiManager.ipAddress !== "" ? wifiManager.ipAddress : "---"; color: Theme.textMain; font.bold: true; font.pixelSize: 16 }
                        }
                        ColumnLayout {
                            Text { text: "信号强度"; color: Theme.textMuted; font.pixelSize: 12 }
                            Text { text: wifiManager.connected ? wifiManager.signalStrength + " %" : "---"; color: Theme.primaryColor; font.bold: true; font.pixelSize: 16 }
                        }
                        Item { Layout.fillWidth: true }
                        // Disconnect button
                        Rectangle {
                            width: 90; height: 34; radius: 8
                            color: wifiManager.connected ? "#FF4D4D" : Theme.borderDark
                            visible: wifiManager.connected
                            Text { anchors.centerIn: parent; text: "断开连接"; color: "white"; font.bold: true; font.pixelSize: 12 }
                            MouseArea { anchors.fill: parent; onClicked: wifiManager.disconnect() }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderDark }

                    // connect status
                    Text { id: connectStatusText; text: ""; font.pixelSize: 12; visible: text !== "" }

                    // scan row
                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "可用网络"; color: Theme.textMuted; font.pixelSize: 13; font.weight: Font.Medium }
                        Item { Layout.fillWidth: true }
                        Rectangle {
                            width: 100; height: 32; radius: 8
                            color: Theme.primaryColor
                            Row { anchors.centerIn: parent; spacing: 8
                                // Scan/Wait Icon
                                Item {
                                    width: 14; height: 14
                                    visible: !wifiManager.scanning
                                    Rectangle { width: 10; height: 10; radius: 5; border.color: "white"; border.width: 1.5; color: "transparent" }
                                    Rectangle { width: 6; height: 1.5; color: "white"; rotation: 45; x: 8; y: 8 }
                                }
                                Rectangle {
                                    width: 12; height: 12; radius: 6; color: "transparent"
                                    border.color: "white"; border.width: 2
                                    visible: wifiManager.scanning
                                    RotationAnimation on rotation { from: 0; to: 360; duration: 1000; loops: Animation.Infinite; running: wifiManager.scanning }
                                }
                                Text { text: wifiManager.scanning ? "刷新中..." : "扫描"; color: "white"; font.bold: true; font.pixelSize: 12 }
                            }
                            MouseArea { anchors.fill: parent; enabled: !wifiManager.scanning; onClicked: wifiManager.scan() }
                        }
                    }

                    // network list
                    Repeater {
                        model: networkListModel
                        Rectangle {
                            Layout.fillWidth: true; height: 48; radius: 8
                            color: model.active ? "#2618A9E6" : Theme.backgroundColor
                            border.color: model.active ? Theme.primaryColor : Theme.borderDark
                            border.width: model.active ? 1 : 1

                            RowLayout {
                                anchors { fill: parent; margins: 12 }
                                // Signal bars icon
                                Row {
                                    spacing: 2; width: 22; height: 13
                                    Rectangle { width: 3; height: 4; radius: 1; anchors.bottom: parent.bottom; color: model.signal > 0 ? (model.signal > 40 ? "#2DCE89" : "#FF9F43") : Theme.borderDark }
                                    Rectangle { width: 3; height: 7; radius: 1; anchors.bottom: parent.bottom; color: model.signal > 30 ? (model.signal > 40 ? "#2DCE89" : "#FF9F43") : Theme.borderDark }
                                    Rectangle { width: 3; height: 10; radius: 1; anchors.bottom: parent.bottom; color: model.signal > 60 ? "#2DCE89" : Theme.borderDark }
                                    Rectangle { width: 3; height: 13; radius: 1; anchors.bottom: parent.bottom; color: model.signal > 85 ? "#2DCE89" : Theme.borderDark }
                                }
                                Text { text: model.ssid; color: Theme.textMain; font.bold: model.active; font.pixelSize: 14; Layout.fillWidth: true }
                                // Lock Icon
                                Item {
                                    width: 14; height: 14
                                    visible: model.secure
                                    Rectangle { y: 6; width: 12; height: 8; radius: 1; color: Theme.textMuted }
                                    Rectangle { x: 3; width: 6; height: 7; radius: 3; color: "transparent"; border.color: Theme.textMuted; border.width: 1.5 }
                                }
                                Text { text: model.signal + "%"; color: Theme.textMuted; font.pixelSize: 12; width: 38 }
                                Rectangle {
                                    width: model.active ? 60 : 50; height: 28; radius: 6
                                    color: model.active ? "#FF4D4D" : "#18A9E6"
                                    Text {
                                        anchors.centerIn: parent
                                        text: model.active ? "断开" : "连接"
                                        color: "white"
                                        font.bold: true
                                        font.pixelSize: 12
                                    }
                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: {
                                            if (model.active) {
                                                wifiManager.disconnect()
                                            } else {
                                                connectDialog.targetSsid = model.ssid
                                                passwordInput.text = ""
                                                connectDialog.visible = true
                                                Qt.callLater(function() {
                                                    passwordInput.forceActiveFocus()
                                                    page.passwordKeyboardTarget = passwordInput
                                                })
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // empty hint
                    Text {
                        text: "点击「扫描」按钮搜索附近 WiFi 网络"
                        color: Theme.textMuted; font.pixelSize: 13
                        Layout.alignment: Qt.AlignHCenter
                        visible: networkListModel.count === 0 && !wifiManager.scanning
                    }
                }
            }

            // ══ SECTION: Screen Brightness ══════════════════════════════════
            Rectangle {
                Layout.leftMargin: 32; Layout.rightMargin: 32
                Layout.fillWidth: true
                Layout.preferredHeight: brightnessContent.implicitHeight + 32
                color: Theme.panelColor; radius: Theme.defaultRadius
                border.color: Theme.borderDark; border.width: 1

                ColumnLayout {
                    id: brightnessContent
                    anchors { fill: parent; margins: 16 }
                    spacing: 14

                    RowLayout {
                        Layout.fillWidth: true
                        Text { text: "屏幕亮度"; color: Theme.textMuted; font.pixelSize: 13; font.weight: Font.Medium }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: page.screenBrightness + "%"
                            color: Theme.primaryColor
                            font.bold: true
                            font.pixelSize: 16
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 14

                        Text { text: "低"; color: Theme.textMuted; font.pixelSize: 12; Layout.preferredWidth: 24 }

                        Slider {
                            id: brightnessSlider
                            Layout.fillWidth: true
                            from: 1
                            to: 100
                            stepSize: 1
                            value: page.screenBrightness

                            onMoved: {
                                page.screenBrightness = Math.round(value)
                                appCore.setScreenBrightness(page.screenBrightness)
                            }

                            background: Rectangle {
                                x: brightnessSlider.leftPadding
                                y: brightnessSlider.topPadding + brightnessSlider.availableHeight / 2 - height / 2
                                width: brightnessSlider.availableWidth
                                height: 8
                                radius: 4
                                color: Theme.borderDark

                                Rectangle {
                                    width: brightnessSlider.visualPosition * parent.width
                                    height: parent.height
                                    radius: 4
                                    color: Theme.primaryColor
                                }
                            }

                            handle: Rectangle {
                                x: brightnessSlider.leftPadding + brightnessSlider.visualPosition * (brightnessSlider.availableWidth - width)
                                y: brightnessSlider.topPadding + brightnessSlider.availableHeight / 2 - height / 2
                                width: 26
                                height: 26
                                radius: 13
                                color: "white"
                                border.color: Theme.primaryColor
                                border.width: 2
                            }
                        }

                        Text { text: "高"; color: Theme.textMuted; font.pixelSize: 12; Layout.preferredWidth: 24 }
                    }
                }
            }

            // ══ SECTION: 关于 ════════════════════════════════════════════════
            Text { text: "关于"; color: Theme.primaryColor; font.bold: true; font.pixelSize: 20; Layout.leftMargin: 32 }

            Rectangle {
                Layout.leftMargin: 32; Layout.rightMargin: 32
                Layout.fillWidth: true
                Layout.preferredHeight: aboutCol.implicitHeight + 32
                color: Theme.panelColor; radius: Theme.defaultRadius
                border.color: Theme.borderDark; border.width: 1

                ColumnLayout {
                    id: aboutCol
                    anchors { fill: parent; margins: 20 }
                    spacing: 0

                    // Logo row
                    RowLayout {
                        Layout.fillWidth: true; spacing: 16
                        Rectangle {
                            width: 64; height: 64; radius: 16
                            color: Theme.primaryColor
                            Image {
                                anchors.centerIn: parent
                                width: 44; height: 44
                                source: "qrc:/lungs_icon.png"
                                fillMode: Image.PreserveAspectFit
                            }
                        }
                        ColumnLayout {
                            spacing: 4
                            Text { text: "标准呼吸模拟器"; color: Theme.textMain; font.bold: true; font.pixelSize: 22 }
                            Text { text: "Standard Breathing Simulator"; color: Theme.textMuted; font.pixelSize: 14 }
                        }
                        Item { Layout.fillWidth: true }
                        Image {
                            width: 80; height: 80
                            source: "qrc:/erweima.png"
                            fillMode: Image.PreserveAspectFit
                        }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.borderDark; Layout.topMargin: 16; Layout.bottomMargin: 16 }

                    // Info rows
                    Repeater {
                        model: [
                            { label: "软件版本",  value: "v2.0.3 " },
                            { label: "公司名称",  value: "四川淯源仪器有限公司" },
                            { label: "联系电话",  value: "17002812306/17381804496" }
                        ]
                        RowLayout {
                            Layout.fillWidth: true
                            Layout.bottomMargin: 12
                            Text { text: modelData.label; color: Theme.textMuted; font.pixelSize: 13; Layout.preferredWidth: 100 }
                            Text { text: modelData.value; color: Theme.textMain; font.bold: true; font.pixelSize: 14 }
                        }
                    }
                }
            }

            // padding bottom
            Item { Layout.preferredHeight: 32 }
        }
    }

    FullKeyboard {
        id: wifiPasswordKeyboard
        z: 200
        width: Math.min(900, page.width - 48)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: visible ? 20 : -height - 20
        visible: page.passwordKeyboardTarget !== null

        Behavior on anchors.bottomMargin {
            NumberAnimation { duration: 220; easing.type: Easing.OutCubic }
        }

        onKeyClicked: {
            if (page.passwordKeyboardTarget) {
                var pos = page.passwordKeyboardTarget.cursorPosition
                page.passwordKeyboardTarget.text = page.passwordKeyboardTarget.text.slice(0, pos) + key + page.passwordKeyboardTarget.text.slice(pos)
                page.passwordKeyboardTarget.cursorPosition = pos + key.length
            }
        }
        onBackspaceClicked: {
            if (page.passwordKeyboardTarget && page.passwordKeyboardTarget.cursorPosition > 0) {
                var pos = page.passwordKeyboardTarget.cursorPosition
                page.passwordKeyboardTarget.text = page.passwordKeyboardTarget.text.slice(0, pos - 1) + page.passwordKeyboardTarget.text.slice(pos)
                page.passwordKeyboardTarget.cursorPosition = pos - 1
            }
        }
        onDoneClicked: page.passwordKeyboardTarget = null
        onHideClicked: page.passwordKeyboardTarget = null
    }
}
