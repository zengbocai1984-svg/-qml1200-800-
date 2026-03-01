import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Button {
    id: control
    property bool isActive: false
    property string iconSource: ""

    Layout.fillWidth: true
    Layout.preferredHeight: 110
    Layout.leftMargin: 0
    Layout.rightMargin: 0
    Layout.topMargin: 1
    Layout.bottomMargin: 1

    padding: 0

    contentItem: Item {
        anchors.fill: parent
        clip: true
        Column {
            anchors.centerIn: parent
            spacing: 2

            Image {
                width: 54
                height: 54
                anchors.horizontalCenter: parent.horizontalCenter
                source: control.iconSource
                fillMode: Image.PreserveAspectFit
                smooth: true
                // In linuxfb, we use opacity to show "inactive" state
                opacity: control.isActive ? 1.0 : 0.7
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: control.text
                font.pixelSize: Theme.fontSizeLarge
                font.family: Theme.fontFamily
                font.bold: true
                color: control.isActive ? Theme.textDark : Theme.textMuted
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }

    background: Rectangle {
        color: control.isActive ? Theme.primaryColor : "transparent"
        radius: 0 
    }
}
