import QtQuick 2.15

Item {
    id: splash
    anchors.fill: parent
    visible: opacity > 0
    opacity: 1

    property int bootDuration: 3600
    property real pulse: 0

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.00; color: "#040E1E" }
            GradientStop { position: 1.00; color: "#054C68" }
        }
    }

    Canvas {
        id: gridCanvas
        anchors.fill: parent
        opacity: 1.0
        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            ctx.strokeStyle = "rgba(80, 220, 240, 0.22)"
            ctx.lineWidth = 1
            for (var x = 0; x <= width; x += 64) {
                ctx.beginPath()
                ctx.moveTo(x, 0)
                ctx.lineTo(x, height)
                ctx.stroke()
            }
            for (var y = 0; y <= height; y += 64) {
                ctx.beginPath()
                ctx.moveTo(0, y)
                ctx.lineTo(width, y)
                ctx.stroke()
            }
        }
    }

    Item {
        id: ringLayer
        anchors.centerIn: parent
        width: 900
        height: 360
        opacity: 0.78

        Repeater {
            model: 6
            Rectangle {
                anchors.centerIn: parent
                width: 300 + index * 110 + splash.pulse * (index + 1) * 6
                height: 120 + index * 48 + splash.pulse * (index + 1) * 2.5
                radius: height / 2
                color: "transparent"
                border.width: 2
                border.color: "#29E2FF"
                opacity: 0.40 - index * 0.045
            }
        }

        RotationAnimation on rotation {
            from: -1.5
            to: 1.5
            duration: 2800
            loops: Animation.Infinite
            easing.type: Easing.InOutSine
        }
    }

    SequentialAnimation on pulse {
        loops: Animation.Infinite
        NumberAnimation { from: 0; to: 1; duration: 1300; easing.type: Easing.InOutSine }
        NumberAnimation { from: 1; to: 0; duration: 1300; easing.type: Easing.InOutSine }
    }

    Column {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 304
        width: parent.width
        spacing: 18

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "肺功能仪校准装置"
            color: "#EEFCFF"
            font.family: "Microsoft YaHei UI"
            font.pixelSize: 88
            font.bold: true

            style: Text.Raised
            styleColor: "#00111A"
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "PULMONARY FUNCTION CALIBRATION DEVICE"
            color: "#6EEBFF"
            font.family: "Bahnschrift"
            font.pixelSize: 24
            opacity: 0.95
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 640
            height: 4
            color: "#00E0FF"
            opacity: 0.95
        }
    }

    Rectangle {
        id: progressTrack
        anchors.horizontalCenter: parent.horizontalCenter
        y: 590
        width: 520
        height: 10
        color: "#446C79"
        opacity: 0.72
    }

    Rectangle {
        id: progressFill
        x: progressTrack.x
        y: progressTrack.y
        width: 374
        height: progressTrack.height
        color: "#00DCFF"
        opacity: 0.95

        SequentialAnimation on width {
            loops: Animation.Infinite
            NumberAnimation { to: 505; duration: 1800; easing.type: Easing.InOutQuad }
            NumberAnimation { to: 374; duration: 900; easing.type: Easing.InOutQuad }
        }
    }

    Rectangle {
        id: scanLine
        width: parent.width
        height: 110
        y: -height
        opacity: 0.18
        gradient: Gradient {
            GradientStop { position: 0.00; color: "transparent" }
            GradientStop { position: 0.50; color: "#64ECFF" }
            GradientStop { position: 1.00; color: "transparent" }
        }

        SequentialAnimation on y {
            loops: Animation.Infinite
            NumberAnimation { from: -scanLine.height; to: splash.height; duration: 2400; easing.type: Easing.InOutQuad }
            PauseAnimation { duration: 420 }
        }
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.AllButtons
    }

    Timer {
        interval: splash.bootDuration
        running: true
        repeat: false
        onTriggered: fadeOut.start()
    }

    NumberAnimation {
        id: fadeOut
        target: splash
        property: "opacity"
        to: 0
        duration: 520
        easing.type: Easing.InOutQuad
    }
}
