QT += core gui charts serialport sql network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++14


# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += main.cpp

# 测试程序源文件
# 注释掉不需要编译的测试文件
# SOURCES += test_ats26_curve3.cpp

# 导入模块
include(./Common/Common.pri)
include(./MainWindow/MainWindow.pri)
include(./Module_Home/Module_Home.pri)
include(./Module_ATS_24/Module_ATS_24.pri)
include(./Module_ATS_26/Module_ATS_26.pri)
include(./Module_C1_C13/Module_C1_C13.pri)
include(./Module_Calibration/Module_Calibration.pri)
include(./Module_Customize/Module_Customize.pri)


# Windows 平台特定设置
win32 {
    LIBS += -lsetupapi -lhid
    DEFINES += _UNICODE UNICODE
}


# MinGW 编译器设置
QMAKE_CXXFLAGS += -std=c++14

# 软件图标ICON
RC_ICONS += Resources/logo.ico

# Default rules for deployment.
target.path = /root/Pulmonary/bin
INSTALLS += target

# Deploy launcher script with Qt environment variables
launcher.files = run_pulmonary.sh
launcher.path = /root/Pulmonary/bin
INSTALLS += launcher

RESOURCES += \
    Resources.qrc

# 创建独立的测试程序目标
# ATS26曲线3测试程序
ats26_curve3_test.name = ats26_curve3_test
ats26_curve3_test.input = test_ats26_curve3.cpp
ats26_curve3_test.CONFIG += no_link
ats26_curve3_test.depends = Common
ats26_curve3_test.commands = $${QMAKE_CXX} $${QMAKE_CXXFLAGS} ${QMAKE_CXXFLAGS_RELEASE} \
                           -I. -I\"$${PWD}\" \
                           -o $${PWD}/ats26_curve3_test$${TARGET_EXT} \
                           $${PWD}/test_ats26_curve3.cpp $${PWD}/Common/ATS26CurveGenerator.cpp \
                           -L$${PWD}/Common -lCommon -L$${QT_INSTALL_LIBS} -lQt5Core -lQt5Gui
ats26_curve3_test.output = ats26_curve3_test$${TARGET_EXT}

QMAKE_EXTRA_COMPILERS += ats26_curve3_test
