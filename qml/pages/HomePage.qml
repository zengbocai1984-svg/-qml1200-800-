import QtQuick 2.15
import QtQuick.Controls 2.15
import ".."

Item {
    id: page
    width: 1000  // total 1280 - sidebar 200
    height: 800

    Rectangle {
        anchors.fill: parent
        color: Theme.backgroundColor
    }

    Text {
        anchors.centerIn: parent
        text: "Home Page - Module_Home"
        font.pixelSize: Theme.fontSizeTitle
        color: Theme.textColor
    }
}
