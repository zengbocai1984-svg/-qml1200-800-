import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Button {
    id: control
    property bool isActive: false
    property string iconText: "•"

    Layout.fillWidth: true
    Layout.preferredHeight: 80
    Layout.leftMargin: 8
    Layout.rightMargin: 8
    Layout.topMargin: 4
    Layout.bottomMargin: 4

    // Remove default button padding so contentItem fills the full area
    padding: 0

    contentItem: Item {
        // No implicitWidth/Height binding to control to avoid binding loops
        clip: true

        Column {
            anchors.centerIn: parent
            spacing: 4

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: control.iconText
                font.pixelSize: 24
                color: control.isActive ? Theme.primaryColor : Theme.textMuted
                horizontalAlignment: Text.AlignHCenter
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: control.text
                font.pixelSize: Theme.fontSizeSmall
                font.family: Theme.fontFamily
                font.bold: true
                color: control.isActive ? Theme.primaryColor : Theme.textMuted
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }

    background: Rectangle {
        color: control.isActive ? "#1518A9E6" : "transparent"
        border.color: control.isActive ? Theme.primaryColor : "transparent"
        border.width: 2
        radius: Theme.defaultRadius

        // left accent bar when active
        Rectangle {
            visible: control.isActive
            width: 3; height: parent.height * 0.8
            anchors { left: parent.left; verticalCenter: parent.verticalCenter }
            color: Theme.primaryColor
            radius: 2
        }
    }
}
