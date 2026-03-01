import QtQuick 2.15

pragma Singleton

QtObject {
    property bool isDarkMode: false

    // Dynamic colors based on theme
    property color backgroundColor: isDarkMode ? "#13161C" : "#F4F6F9"
    property color sidebarColor: isDarkMode ? "#1B2028" : "#FFFFFF"
    property color panelColor: isDarkMode ? "#212732" : "#FFFFFF"
    property color primaryColor: isDarkMode ? "#18A9E6" : "#0A84FF"
    property color accentGreen: isDarkMode ? "#B3E600" : "#34C759"
    property color borderDark: isDarkMode ? "#2B3240" : "#E5E7EB"
    property color gridLineColor: isDarkMode ? "#2C3442" : "#E5E7EB"
    
    property color textMain: isDarkMode ? "#FFFFFF" : "#111827"
    property color textMuted: isDarkMode ? "#79869E" : "#6B7280"
    property color textDark: isDarkMode ? "#13161C" : "#FFFFFF"

    // Fonts (constant)
    readonly property string fontFamily: "Source Han Sans CN, WenQuanYi Zen Hei, Inter, Roboto, sans-serif"
    readonly property int fontSizeSmall: 14
    readonly property int fontSizeNormal: 16
    readonly property int fontSizeLarge: 22
    readonly property int fontSizeTitle: 28
    readonly property int fontSizeIcon: 24

    // Sizes (constant)
    readonly property int sidebarWidth: 160
    readonly property int defaultMargin: 16
    readonly property int defaultRadius: 8
}
