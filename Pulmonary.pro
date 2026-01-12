QT += core gui charts serialport sql network widgets

CONFIG += c++11

SOURCES += main.cpp

# Common
HEADERS += \
    Common/Common.h \
    Common/LungFunctionCalculator.h \
    Common/MotorController.h \
    Common/ObjectPool.h \
    Common/ATS24CurveGenerator.h \
    Common/ATS26CurveGenerator.h \
    Common/C1C13CurveGenerator.h \
    Common/VolumeTimeIntegrator.h \
    Common/ATS26CurveCalibration.h \
    Common/ATS26HybridController.h \
    Common/ATS26HardcodedCurves.h \
    Common/ATS24HardcodedCurves.h

SOURCES += \
    Common/Common.cpp \
    Common/LungFunctionCalculator.cpp \
    Common/MotorController.cpp \
    Common/ObjectPool.cpp \
    Common/ATS24CurveGenerator.cpp \
    Common/ATS26CurveGenerator.cpp \
    Common/C1C13CurveGenerator.cpp \
    Common/VolumeTimeIntegrator.cpp \
    Common/ATS26CurveCalibration.cpp \
    Common/ATS26HybridController.cpp \
    Common/ATS26HardcodedCurves.cpp \
    Common/ATS24HardcodedCurves.cpp

# MainWindow
FORMS   += MainWindow/Form_Confirm.ui MainWindow/MainWindow.ui
HEADERS += MainWindow/Form_Confirm.h MainWindow/MainWindow.h
SOURCES += MainWindow/Form_Confirm.cpp MainWindow/MainWindow.cpp

# Home
FORMS   += Module_Home/Form_Home.ui
HEADERS += Module_Home/Form_Home.h Module_Home/CustomChartView.h
SOURCES += Module_Home/Form_Home.cpp Module_Home/CustomChartView.cpp

# ATS-24
FORMS   += Module_ATS_24/Form_ATS_24.ui
HEADERS += Module_ATS_24/Form_ATS_24.h
SOURCES += Module_ATS_24/Form_ATS_24.cpp

# ATS-26
FORMS   += Module_ATS_26/Form_ATS_26.ui
HEADERS += Module_ATS_26/Form_ATS_26.h
SOURCES += Module_ATS_26/Form_ATS_26.cpp

# C1-C13
FORMS   += Module_C1_C13/Form_C1_C13.ui
HEADERS += Module_C1_C13/Form_C1_C13.h
SOURCES += Module_C1_C13/Form_C1_C13.cpp

# Calibration
FORMS   += Module_Calibration/Form_Calibration.ui
HEADERS += Module_Calibration/Form_Calibration.h
SOURCES += Module_Calibration/Form_Calibration.cpp

# Customize
FORMS   += Module_Customize/Dialog_CalibrationSettings.ui Module_Customize/Form_Customize.ui
HEADERS += Module_Customize/Dialog_CalibrationSettings.h Module_Customize/Dialog_NumericKeypad.h Module_Customize/Form_Customize.h
SOURCES += Module_Customize/Dialog_CalibrationSettings.cpp Module_Customize/Dialog_NumericKeypad.cpp Module_Customize/Form_Customize.cpp

RESOURCES += Resources.qrc

win32 {
    LIBS += -lsetupapi -lhid
    RC_ICONS += Resources/logo.ico
}

# Deployment Configuration
# This installs the binary to /root/Pulmonary/bin
target.path = /root/Pulmonary/bin

# This installs the startup script to the same directory
scripts.files = run_pulmonary.sh
scripts.path = /root/Pulmonary/bin

INSTALLS += target scripts
