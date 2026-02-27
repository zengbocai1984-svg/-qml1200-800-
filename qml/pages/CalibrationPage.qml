import QtQuick 2.15
import QtQuick.Controls 2.15
import ".."

Item {
    id: page
    width: 1000
    height: 800

    Rectangle {
        anchors.fill: parent
        color: Theme.backgroundColor
    }

    Text {
        anchors.centerIn: parent
        text: "Calibration Page"
        font.pixelSize: Theme.fontSizeTitle
        color: Theme.textColor
    }
}
