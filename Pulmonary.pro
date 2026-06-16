QT += core gui charts serialport sql network widgets qml quick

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
    Common/ATS26CurveSource.h \
    Common/C1C13CurveGenerator.h \
    Common/MVVCurveGenerator.h \
    Common/MVVDriftCompensation.h \
    Common/CurveSpeedCalibration.h \
    Common/CurveMotorCommand.h \
    Common/VolumeTimeIntegrator.h \
    Common/ATS26CurveCalibration.h \
    Common/ATS26HybridController.h \
    Common/ATS26HardcodedCurves.h \
    Common/ATS24HardcodedCurves.h \
    Common/AppController.h \
    Common/ResetTargetSelection.h \
    Common/VolumeTravelCompensation.h \
    Common/WifiManager.h

SOURCES += \
    Common/Common.cpp \
    Common/LungFunctionCalculator.cpp \
    Common/MotorController.cpp \
    Common/ObjectPool.cpp \
    Common/ATS24CurveGenerator.cpp \
    Common/ATS26CurveGenerator.cpp \
    Common/C1C13CurveGenerator.cpp \
    Common/MVVCurveGenerator.cpp \
    Common/VolumeTimeIntegrator.cpp \
    Common/ATS26CurveCalibration.cpp \
    Common/ATS26HybridController.cpp \
    Common/ATS26HardcodedCurves.cpp \
    Common/ATS24HardcodedCurves.cpp \
    Common/AppController.cpp \
    Common/WifiManager.cpp

RESOURCES += qml.qrc \
             Resources.qrc
target.path = /root/Pulmonary/bin
scripts.files = run_pulmonary.sh
scripts.path = /root/Pulmonary/bin
INSTALLS += target scripts
