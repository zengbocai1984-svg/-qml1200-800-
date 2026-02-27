import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import "components"
import "pages"

Window {
    id: mainWindow
    width: 1200
    height: 800
    visible: true
    title: qsTr("Pulmonary Simulator")

    maximumWidth: 1200
    maximumHeight: 800
    minimumWidth: 1200
    minimumHeight: 800

    property string currentPage: "ATS24Page"

    RowLayout {
        anchors.fill: parent
        spacing: 0

        // Sidebar
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: Theme.sidebarWidth
            color: Theme.sidebarColor

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: Theme.defaultMargin
                spacing: Theme.defaultMargin

                // Logo/Title Area
                Item {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 120
                    Layout.alignment: Qt.AlignTop | Qt.AlignHCenter

                    Rectangle {
                        anchors.centerIn: parent
                        width: 60; height: 60
                        color: Theme.primaryColor
                        radius: 12
                        Text {
                            anchors.centerIn: parent
                            text: "~"
                            color: "white"
                            font.pixelSize: 32
                            font.bold: true
                        }
                    }
                }

                NavigationButton {
                    iconText: "≋"
                    text: "ATS-24"
                    isActive: currentPage === "ATS24Page"
                    onClicked: {
                        currentPage = "ATS24Page"
                        stackView.replace("qrc:/qml/pages/ATS24Page.qml")
                    }
                }

                NavigationButton {
                    iconText: "≈"
                    text: "ATS-26"
                    isActive: currentPage === "ATS26Page"
                    onClicked: {
                        currentPage = "ATS26Page"
                        stackView.replace("qrc:/qml/pages/ATS26Page.qml")
                    }
                }

                NavigationButton {
                    iconText: "∿"
                    text: "C1-C13"
                    isActive: currentPage === "C1C13Page"
                    onClicked: {
                        currentPage = "C1C13Page"
                        stackView.replace("qrc:/qml/pages/C1C13Page.qml")
                    }
                }

                NavigationButton {
                    iconText: "⎚"
                    text: "CALIB"
                    isActive: currentPage === "CalibrationPage"
                    onClicked: {
                        currentPage = "CalibrationPage"
                        stackView.replace("qrc:/qml/pages/CalibrationPage.qml")
                    }
                }

                Item { Layout.fillHeight: true } // Spacer

                NavigationButton {
                    iconText: "⚙"
                    text: "SETTINGS"
                    isActive: currentPage === "CustomizePage"
                    onClicked: {
                        currentPage = "CustomizePage"
                        stackView.replace("qrc:/qml/pages/CustomizePage.qml")
                    }
                }
                
                Item { Layout.preferredHeight: 20 }
                Layout.preferredWidth: 100

            }
        }

        // Main Content Area
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: Theme.backgroundColor

            StackView {
                id: stackView
                anchors.fill: parent
                initialItem: "qrc:/qml/pages/ATS24Page.qml"
                
                // Add fade transitions
                replaceEnter: Transition {
                    PropertyAnimation {
                        property: "opacity"
                        from: 0
                        to: 1
                        duration: 200
                    }
                }
                replaceExit: Transition {
                    PropertyAnimation {
                        property: "opacity"
                        from: 1
                        to: 0
                        duration: 200
                    }
                }
            }
        }
    }
}
