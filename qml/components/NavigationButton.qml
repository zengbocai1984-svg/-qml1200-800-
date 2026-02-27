import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Button {
    id: control
    property string activeBorderColor: Theme.borderDark
    property string inactiveBorderColor: "transparent"
    property bool isActive: false
    property string iconText: "•"

    Layout.fillWidth: true
    Layout.preferredHeight: 80
    
    // We want the button to be a square/rounded rect inside the sidebar
    Layout.leftMargin: 10
    Layout.rightMargin: 10
    Layout.topMargin: 4
    Layout.bottomMargin: 4

    contentItem: ColumnLayout {
        spacing: 4
        anchors.centerIn: parent
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: control.iconText
            font.pixelSize: 28
            color: control.isActive ? Theme.primaryColor : Theme.textMuted
            horizontalAlignment: Text.AlignHCenter
        }
        Text {
            Layout.alignment: Qt.AlignHCenter
            text: control.text
            font.pixelSize: Theme.fontSizeSmall
            font.family: Theme.fontFamily
            font.bold: true
            color: control.isActive ? Theme.primaryColor : Theme.textMuted
            horizontalAlignment: Text.AlignHCenter
        }
    }

    background: Rectangle {
        color: "transparent"
        border.color: control.isActive ? Theme.borderDark : "transparent"
        border.width: 2
        radius: Theme.defaultRadius
        opacity: control.hovered ? 0.8 : 1.0
    }
}
