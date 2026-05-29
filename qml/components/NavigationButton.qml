import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import ".."

Button {
    id: control
    property bool isActive: false
    property string iconSource: ""
    property string iconSourceLight: iconSource
    property string iconSourceDark: iconSource
    property string iconSourceActive: iconSource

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
                source: control.isActive
                        ? (control.iconSourceActive !== "" ? control.iconSourceActive : control.iconSource)
                        : (Theme.isDarkMode
                           ? (control.iconSourceDark !== "" ? control.iconSourceDark : control.iconSource)
                           : (control.iconSourceLight !== "" ? control.iconSourceLight : control.iconSource))
                fillMode: Image.PreserveAspectFit
                smooth: true
                opacity: 1.0
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: control.text
                font.pixelSize: Theme.fontSizeLarge
                font.family: Theme.fontFamily
                font.bold: true
                color: control.isActive ? "white" : Theme.textMuted
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }

    background: Rectangle {
        color: control.isActive ? Theme.primaryColor : "transparent"
        radius: 0 
    }
}
