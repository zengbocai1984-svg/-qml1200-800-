#ifndef COMMON_H
#define COMMON_H

#include <QDebug>
#include <QString>
#include <QDateTime>
#include <QWidget>
#include <QList>
#include <QMessageBox>
#include <QFile>
#include <QGuiApplication>
#include <QSettings>
#include "ObjectPool.h"

#if _MSC_VER >= 1600
#pragma execution_character_set("utf-8")
#endif

// 打印调试信息
#define cout qDebug () << "{" << __FILE__ << ":" << __LINE__ << QDateTime::currentDateTime ().toString ("hh:mm:ss") << "}"

// 不适用字符
#define N_A "N/A"

// 曲线类型
#define ATS_24_NAME "美国胸腔协会ATS24条标准曲线"
#define ATS_26_NAME "美国胸腔协会ATS26条标准曲线"
#define ATS_C1_C13_NAME "美国胸腔协会C1-C13条标准曲线"

// 模拟呼气分类枚举
enum Type_Simulate
{
    Type_ATS_24 = 0, // ATS24条标准曲线
    Type_ATA_26,     // ATS26条标准曲线
    Type_C1_C13,     // 欧洲标准曲线
    Type_Calibration // 校准模式
};

// 为ATS-26模块定义的模拟类型
#define SIMULATE_TYPE_ATS26 Type_ATA_26

// 校准参数结构体
struct CalibrationParams
{
    // 速度控制参数
    uint16_t oneSpeedValue;  // 速度转换系数 (1L/s对应的电机速度单位)
    uint32_t oneCricleValue; // 容积转换系数 (1L对应的编码器单位)
    int      controlPeriod;  // 控制周期 (ms)

    // 位置控制参数
    double positionKp;           // 位置校正增益
    double maxCorrection;        // 最大补偿限幅 (L/s)
    int    positionReadInterval; // 位置读取间隔 (周期数)

    // 前馈补偿参数
    double lookAheadTime;     // 前馈补偿时间 (s)
    double smoothingNormal;   // 平滑系数 (常规区域)
    double smoothingCritical; // 平滑系数 (峰值区域)

    // 默认值
    static CalibrationParams getDefault ()
    {
        CalibrationParams params;
        params.oneSpeedValue        = 1229;
        params.oneCricleValue       = 40700;
        params.controlPeriod        = 10;
        params.positionKp           = 0.0005;
        params.maxCorrection        = 0.5;
        params.positionReadInterval = 5;
        params.lookAheadTime        = 0.30;
        params.smoothingNormal      = 0.60;
        params.smoothingCritical    = 0.30;
        return params;
    }
};

// 校准数据结构
struct CalibrationData
{
    uint8_t volume;
    uint8_t number;
    uint8_t speed;
};

// CRC校验码计算
QByteArray calculateCRC (const QByteArray &data);

// 读取配置文件
QString getConfigItem (QString filePath, QString term, QString item);

// 设置配置文件
void setConfigItem (QString filePath, QString term, QString item, QString value);

class Common
{
  public:
    Common ();
};

#endif // COMMON_H
